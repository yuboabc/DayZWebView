"""Serve the DZWebView expedition and daily check-in UI from one local origin."""
import argparse
import io
import time
from texture import transport
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import unquote, urlsplit

BASE = Path(__file__).resolve().parent
GUI = BASE / "gui"
ART = BASE.parent.parent / "source" / "DZWebViewDemo" / "gui"
SAMPLES = {"/gui/shared/images/" + n: ART / n for n in (
    "compass_ca.paa", "compass.png", "lookout_co.paa", "lookout.png", "north_co.paa", "north.png"
)}
TYPES = {".css": "text/css; charset=utf-8", ".html": "text/html; charset=utf-8",
         ".json": "application/json; charset=utf-8", ".paa": "application/octet-stream",
         ".png": "image/png", ".webp": "image/webp", ".jpg": "image/jpeg", ".jpeg": "image/jpeg"}


class Pages(SimpleHTTPRequestHandler):
    delay = 0.0

    def send_head(self):
        path = unquote(urlsplit(self.path).path)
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
        if target.suffix.lower() not in TYPES or not target.is_file():
            return self.send_error(404)
        info = target.stat()
        size = info.st_size
        mime = TYPES[target.suffix.lower()]
        if self.delay and (target.suffix == ".html" or texture):
            time.sleep(self.delay)
        if texture:
            if target.suffix.lower() not in (".paa", ".png", ".jpg", ".jpeg", ".webp"):
                return self.send_error(404)
            try:
                body = transport(target, info.st_mtime_ns, size)
            except (ImportError, ValueError, OSError) as err:
                self.log_error("Image conversion failed: %s", err)
                return self.send_error(422)
            stream = io.BytesIO(body)
            size = len(body)
            mime = TYPES[".json"]
        else:
            stream = target.open("rb")
        self.send_response(200)
        self.send_header("Content-Type", mime)
        self.send_header("Content-Length", str(size))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        return stream


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=18647)
    parser.add_argument("--delay", type=float, default=0.0, help="Simulate latency per page and texture (seconds)")
    args = parser.parse_args()
    Pages.delay = args.delay
    with ThreadingHTTPServer(("127.0.0.1", args.port), Pages) as server:
        for page in ("expedition", "daily-check-in"):
            print(f"http://127.0.0.1:{server.server_port}/gui/pages/{page}/index.html", flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass
