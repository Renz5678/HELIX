"""On Windows, run mingw32-make gui then python tests/test_gui_responses.py."""

from contextlib import closing
from http.client import HTTPConnection
from pathlib import Path
import socket
import subprocess
import sys
import tempfile
import time
import unittest


SERVER = Path(__file__).resolve().parents[1] / "gui" / "helix-server.exe"


@unittest.skipUnless(sys.platform == "win32", "The GUI server requires Windows")
class ServerResponses(unittest.TestCase):
    def setUp(self):
        root = tempfile.TemporaryDirectory()
        self.addCleanup(root.cleanup)
        self.root = Path(root.name)
        examples = self.root / "examples"
        examples.mkdir()
        self.content = b"first\x00second\xff"
        (examples / "a&b.helix").write_bytes(self.content)

        with socket.socket() as sock:
            sock.bind(("127.0.0.1", 0))
            self.port = sock.getsockname()[1]
        server = subprocess.Popen([SERVER, "--port", str(self.port), "--no-open"], cwd=root.name)
        self.addCleanup(server.wait, timeout=5)
        self.addCleanup(server.terminate)
        for _ in range(100):
            self.assertIsNone(server.poll(), "Server exited during startup")
            try:
                with socket.create_connection(("127.0.0.1", self.port), timeout=1):
                    return
            except OSError:
                time.sleep(0.05)
        self.fail("Server did not start")

    def check_response(self, url, status, expected):
        with closing(HTTPConnection("127.0.0.1", self.port, timeout=5)) as conn:
            conn.request("GET", url)
            response = conn.getresponse()
            self.assertEqual(response.status, status)
            self.assertEqual(int(response.getheader("Content-Length")), len(expected))
            self.assertEqual(response.read(), expected)

    def test_health(self):
        self.check_response("/api/health", 200, b'{"ok":true}')

    def test_file_options(self):
        path = "path=examples%2Fa%26b.helix"
        for query in [path, f"{path}&v=1", f"v=1&{path}", f"otherpath=x&{path}&v=1"]:
            with self.subTest(query=query):
                self.check_response("/api/library/file?" + query, 200, self.content)

    def test_invalid_path(self):
        for query in [
            "path=other/file",
            "otherpath=examples%2Fa%26b.helix",
            "path=examples%2Fa%00b.helix",
            "path=examples%2F%ZZ.helix",
            "path=examples%2F%2",
            "path=examples%2Ftrailing%",
            "path=examples%5Ca%26b.helix",
            "path=examples\\a%26b.helix",
        ]:
            with self.subTest(query=query):
                self.check_response("/api/library/file?" + query, 403, b"Invalid module path")

    def test_serve_index(self):
        # Missing index returns 500
        with closing(HTTPConnection("127.0.0.1", self.port, timeout=5)) as conn:
            conn.request("GET", "/")
            response = conn.getresponse()
            self.assertEqual(response.status, 500)
            response.read()

        # Present gui/dist/index.html is served for /, /index.html, and /index.html?v=1
        gui_dir = self.root / "gui" / "dist"
        gui_dir.mkdir(parents=True)
        html = b"<!doctype html><html><body>HELIX</body></html>"
        (gui_dir / "index.html").write_bytes(html)
        for url in ("/", "/index.html", "/index.html?v=1", "/?tab=editor"):
            with self.subTest(url=url):
                self.check_response(url, 200, html)


if __name__ == "__main__":
    unittest.main()
