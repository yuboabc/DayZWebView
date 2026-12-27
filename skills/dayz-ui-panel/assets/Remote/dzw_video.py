"""DZWebView MP4 transport. Only the HTTP host needs FFmpeg and FFprobe."""
import hashlib
import json
from functools import lru_cache
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import threading

CHUNK = 128 * 1024
INT_MAX = (1 << 31) - 1  # Enforce int, used for one file offset or playback time
SMALL_FILE = 2 * 1024 * 1024
FFMPEG = shutil.which("ffmpeg")
FFPROBE = shutil.which("ffprobe")
NO_WINDOW = getattr(subprocess, "CREATE_NO_WINDOW", 0)
WORK = Path(__file__).resolve().parent
ENCODERS = threading.BoundedSemaphore(2)


def stamp(path):
    stat = path.stat()
    return stat.st_mtime_ns, stat.st_size


def can_segment(size, mode):
    return bool(FFMPEG and FFPROBE and
                (mode == "segments" or (mode == "auto" and size > SMALL_FILE)))


@lru_cache(maxsize=128)
def revision(path, modified_ns, size, mode, seconds):
    # The same source split at different boundaries must never share cached parts.
    digest = hashlib.sha256()
    if can_segment(size, mode):
        digest.update(f"dzw-segments-v2/{seconds}\0".encode())
    with path.open("rb") as stream:
        while block := stream.read(1024 * 1024):
            digest.update(block)
    return digest.hexdigest()


def run(args):
    result = subprocess.run(args, capture_output=True, timeout=90, creationflags=NO_WINDOW)
    if result.returncode:
        raise ValueError(result.stderr.decode(errors="replace")[-400:] or "FFmpeg failed")
    return result.stdout


@lru_cache(maxsize=128)
def video_timing(path, token):
    info = json.loads(run([FFPROBE, "-v", "error", "-protocol_whitelist", "file", "-f", "mov",
                           "-select_streams", "v:0", "-show_entries", "stream=duration,avg_frame_rate:format=duration",
                           "-of", "json", str(path)]))
    if not info.get("streams"):
        raise ValueError("No video stream")
    raw = info["streams"][0].get("duration") or info.get("format", {}).get("duration")
    if not raw:
        raise ValueError("Unknown video duration")
    ms = float(raw) * 1000
    if not 1 <= ms <= INT_MAX:
        raise ValueError("Video duration is outside DayZ millisecond range")
    num, den = map(int, info["streams"][0].get("avg_frame_rate", "0/1").split("/"))
    return round(ms), 1000 * den / num if num else 0


@lru_cache(maxsize=8)
def encode_part(path, token, start, length):
    # Seek to the requested interval. No full-film transcode or client-side FFmpeg.
    # A regular fast-start MP4 works with DayZ's file-only decoder.
    with ENCODERS, tempfile.TemporaryDirectory(prefix=".dzw-video-", dir=WORK) as temp:
        dest = Path(temp) / "part.mp4"
        run([FFMPEG, "-nostdin", "-v", "error", "-protocol_whitelist", "file", "-f", "mov",
             "-ss", f"{start / 1000:.3f}", "-i", str(path), "-t", f"{length / 1000:.3f}",
             "-map", "0:v:0", "-map", "0:a:0?", "-map_metadata", "-1", "-map_chapters", "-1",
             "-vf", "scale=trunc(iw/2)*2:trunc(ih/2)*2", "-c:v", "libx264",
             "-threads", "4", "-preset", "veryfast", "-crf", "19", "-maxrate", "6M",
             "-bufsize", "6M", "-pix_fmt", "yuv420p", "-profile:v", "baseline",
             "-c:a", "aac", "-b:a", "128k", "-movflags", "+faststart", str(dest)])
        return dest.read_bytes()


def transport(path, options, mode, seconds):
    modified, size = stamp(path)
    token = revision(path, modified, size, mode, seconds)
    if options.get("__dzw_v") != [token]:
        return 409, "Video changed after manifest"

    is_part = "__dzw_part" in options
    want_index = options.get("__dzw_stream") == ["1"]
    offset = int(options.get("__dzw_offset", ["0"])[0])
    if offset < 0 or offset % CHUNK:
        return 416, "Unaligned video offset"

    data = None
    part = -1
    if (is_part or want_index) and can_segment(size, mode):
        duration, frame_ms = video_timing(path, token)
        step = seconds * 1000
        # A fractional frame past a boundary does not supply a new frame
        # for a standalone MP4. End at the preceding boundary in that case.
        tail = duration % step
        if 0 < tail < frame_ms - 0.5:
            duration -= tail
        if duration > step:
            if not is_part:
                if offset:
                    return 416, "Expected video descriptor at offset zero"
                return 200, {"Version": 2, "Revision": token, "Duration": duration, "SegmentMs": step}
            part = int(options["__dzw_part"][0])
            start = part * step
            if not 0 <= start < duration:
                return 416, "Invalid video part"
            data = encode_part(path, token, start, min(step, duration - start))

    if is_part and data is None:
        return 416, "Video has no segments"
    if data is None:
        if size > INT_MAX:
            return 413, "Whole-file offsets exceed Enforce int. Use a segment-capable client and FFmpeg."
        if offset >= size:
            return 416, "Invalid video offset"
        with path.open("rb") as stream:
            stream.seek(offset)
            block = stream.read(CHUNK)
        total = size
    else:
        total = len(data)
        if offset >= total:
            return 416, "Invalid part offset"
        block = data[offset:offset + CHUNK]

    if stamp(path) != (modified, size):
        return 409, "Video changed during transfer"
    block += b"\0" * (-len(block) % 4)
    words = struct.unpack(f"<{len(block) // 4}i", block)
    result = {"Version": 1, "Revision": token, "Bytes": total, "Offset": offset, "Words": words}
    if is_part:
        result.update(Version=2, Part=part)
    return 200, result
