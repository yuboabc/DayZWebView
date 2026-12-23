"""Prepare DZWebView image responses. All conversion runs on the HTTP host."""
from functools import lru_cache
from io import BytesIO
import json
from pathlib import Path
import struct


def tag(label, value):
    return b"GGAT" + label + struct.pack("<I", len(value)) + value


def encode_paa(source_file):
    from PIL import Image, ImageOps, ImageStat

    with Image.open(source_file) as src:
        if src.width * src.height > 16 * 1024 * 1024:
            raise ValueError("Image exceeds 16 megapixels")
        img = ImageOps.exif_transpose(src).convert("RGBA")
    source = img.size
    alpha = img.getextrema()[3][0] < 255
    # Store mip levels as standard DXT blocks with a power-of-two canvas.
    # Keep the author's aspect ratio in the response for object-fit/cover.
    w, h = (max(4, min(2048, 1 << (v - 1).bit_length())) for v in source)
    while w * h > 1024 * 1024:
        w = max(4, w // 2)
        h = max(4, h // 2)
    img = img.resize((w, h), Image.Resampling.LANCZOS)
    if not alpha:
        img = img.convert("RGB")
    header = bytearray(struct.pack("<H", 0xFF05 if alpha else 0xFF01))
    avg = [round(x) for x in ImageStat.Stat(img).mean]
    header += tag(b"CGVA", bytes([avg[2], avg[1], avg[0], avg[3] if alpha else 255]))
    header += tag(b"CXAM", b"\xff" * 4)
    if alpha:
        header += tag(b"GALF", struct.pack("<I", 1))
    offsets = [0] * 16
    start = len(header) + 12 + 64 + 2
    levels = bytearray()
    level = 0
    while min(w, h) >= 4:
        stream = BytesIO()
        img.save(stream, format="DDS", pixel_format="DXT5" if alpha else "DXT1")
        blocks = stream.getvalue()[128:]
        if len(blocks) != w * h // (1 if alpha else 2):
            raise ValueError("Expected standard DXT blocks. Use Pillow 12 or later.")
        offsets[level] = start + len(levels)
        levels += struct.pack("<HH", w, h) + len(blocks).to_bytes(3, "little") + blocks
        level += 1
        w, h = w // 2, h // 2
        if min(w, h) >= 4:
            img = img.resize((w, h), Image.Resampling.LANCZOS)
    header += tag(b"SFFO", struct.pack("<16I", *offsets)) + bytes(2)
    return bytes(header + levels + bytes(6)), source


def transport(path: Path, modified_ns: int, size: int):
    """Compatible entry point for tools exporting static .dzw.json files."""
    return transport_bytes(path.suffix.lower(), path.read_bytes())


# Key conversions by the actual content. Replacing a same-size image while
# preserving its timestamp must not reuse an old texture.
@lru_cache(maxsize=24)
def transport_bytes(suffix: str, data: bytes):
    if suffix == ".paa":
        if len(data) > 2097152:
            raise ValueError("PAA exceeds 2 MiB")
        raw, (width, height) = data, (0, 0)
    else:
        raw, (width, height) = encode_paa(BytesIO(data))
    if raw[:4] not in (b"\x01\xffGG", b"\x05\xffGG"):
        raise ValueError("Expected a DXT1 or DXT5 PAA")
    padded = raw + bytes(-len(raw) % 4)
    words = struct.unpack(f"<{len(padded) // 4}i", padded)
    return json.dumps({"Version": 1, "Bytes": len(raw), "Width": width,
                       "Height": height, "Words": words}, separators=(",", ":")).encode("ascii")
