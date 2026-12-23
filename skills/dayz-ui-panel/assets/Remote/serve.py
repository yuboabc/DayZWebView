"""Serve public DZWebView pages, file revisions and textures on one origin."""
import argparse
import hashlib
import io
import json
import time
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, unquote, urlsplit

from texture import transport_bytes

BASE = Path(__file__).resolve().parent
GUI = BASE / "gui"
ART = BASE.parent.parent / "source" / "DZWebViewDemo" / "gui"
SAMPLES = {"/gui/shared/images/" + n: ART / n for n in (
    "compass_ca.paa", "compass.png", "lookout_co.paa", "lookout.png", "north_co.paa", "north.png"
)}
TYPES = {".css": "text/css; charset=utf-8", ".html": "text/html; charset=utf-8",
         ".json": "application/json; charset=utf-8", ".paa": "application/octet-stream",
         ".png": "image/png", ".webp": "image/webp", ".jpg": "image/jpeg", ".jpeg": "image/jpeg"}
IMAGES = (".paa", ".png", ".jpg", ".jpeg", ".webp")


def revision(suffix, data):
    # Bump the tag when changing the texture conversion format.
    digest = hashlib.sha256()
    if suffix in IMAGES:
        digest.update(b"dzw-paa-v1\0")
    digest.update(data)
    return digest.hexdigest()


def manifest():
    # The sample GUI tree is public. The client resolves dependencies itself,
    # including images in CSS, preload links and action steps.
    files = {}
    for path in GUI.rglob("*"):
        suffix = path.suffix.lower()
        if suffix in TYPES and path.is_file() and path.resolve().is_relative_to(GUI.resolve()):
            files[path.relative_to(BASE).as_posix()] = revision(suffix, path.read_bytes())
    for url, path in SAMPLES.items():
        if url[1:] not in files and path.is_file():
            files[url[1:]] = revision(path.suffix.lower(), path.read_bytes())
    return json.dumps({"DZWCache": 1, "Files": files}, separators=(",", ":"),
                      ensure_ascii=False).encode("utf-8")


class Pages(SimpleHTTPRequestHandler):
    delay = 0.0

    def send_head(self):
        url = urlsplit(self.path)
        options = parse_qs(url.query)
        path = unquote(url.path)
        texture = path.endswith(".dzw.json")
        if texture:
            path = path[:-len(".dzw.json")]
        if path == "/":
            path = "/gui/pages/expedition/index.html"
        target = (BASE / path.lstrip("/")).resolve()
        if not target.is_relative_to(GUI.resolve()):
            return self.send_error(404)
        if not target.is_file() and path in SAMPLES:
            target = SAMPLES[path]
        suffix = target.suffix.lower()
        if suffix not in TYPES or not target.is_file() or (texture and suffix not in IMAGES):
            return self.send_error(404)

        listing = suffix == ".html" and options.get("__dzw_manifest") == ["1"]
        if self.delay and (texture or (suffix == ".html" and "__dzw_v" not in options)):
            time.sleep(self.delay)
        mime = TYPES[suffix]
        try:
            if listing:
                body = manifest()
                mime = TYPES[".json"]
            else:
                # Compare and serve the very same bytes, even during a deployment.
                body = target.read_bytes()
                wanted = options.get("__dzw_v")
                if wanted and wanted != [revision(suffix, body)]:
                    return self.send_error(409, "Resource changed after manifest")
                if texture:
                    body = transport_bytes(suffix, body)
                    mime = TYPES[".json"]
        except (ImportError, ValueError, OSError) as err:
            self.log_error("Resource preparation failed: %s", err)
            return self.send_error(422)

        self.send_response(200)
        self.send_header("Content-Type", mime)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        return io.BytesIO(body)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=18647)
    parser.add_argument("--delay", type=float, default=0.0, help="Delay initial page/manifest and texture responses in seconds")
    args = parser.parse_args()
    Pages.delay = args.delay
    with ThreadingHTTPServer(("127.0.0.1", args.port), Pages) as server:
        for page in ("expedition", "daily-check-in"):
            if (GUI / "pages" / page / "index.html").is_file():
                print(f"http://127.0.0.1:{server.server_port}/gui/pages/{page}/index.html", flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass
