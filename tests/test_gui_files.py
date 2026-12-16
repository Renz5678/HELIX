"""Run after mingw32-make gui on Windows with python tests/test_gui_files.py."""

import json
from http.client import HTTPConnection
from pathlib import Path
import socket
import sys
import subprocess
import tempfile
import time
import unittest
from urllib.parse import urlencode


SERVER = Path(__file__).resolve().parents[1] / "gui" / "helix-server.exe"


@unittest.skipUnless(sys.platform == "win32", "The GUI server requires Windows")
class FileOperations(unittest.TestCase):
    def test_overwrite_create(self):
        with tempfile.TemporaryDirectory() as root:
            with socket.socket() as sock:
                sock.bind(("127.0.0.1", 0))
                port = sock.getsockname()[1]

            with subprocess.Popen([SERVER, "--port", str(port), "--no-open"], cwd=root) as server:
                try:
                    relative = "workspace/rules/example.helix"
                    path = Path(root) / relative
                    for _ in range(100):
                        self.assertIsNone(server.poll(), "Server exited during startup")
                        if path.parent.exists():
                            try:
                                with socket.create_connection(("127.0.0.1", port), timeout=1):
                                    break
                            except OSError:
                                pass
                        time.sleep(0.05)
                    else:
                        self.fail("Server did not start")

                    def post(op, body, target=relative):
                        conn = HTTPConnection("127.0.0.1", port, timeout=5)
                        try:
                            query = urlencode({"op": op, "path": target})
                            conn.request("POST", f"/api/fs?{query}", body)
                            response = conn.getresponse()
                            return response.status, json.load(response)
                        finally:
                            conn.close()

                    original = b"original\r\n\x00\xff"
                    self.assertEqual(post("create", original), (200, {"ok": True}))
                    self.assertEqual(path.read_bytes(), original)
                    # Windows also resolves case variants and trailing periods
                    # to the existing file on a normal case-insensitive volume.
                    for target in (relative, relative.replace("rules/example", "Rules/EXAMPLE"), relative + "."):
                        with self.subTest(target=target):
                            status, result = post("create", b"new", target)
                            self.assertEqual(path.read_bytes(), original)
                            self.assertEqual(status, 409)
                            self.assertFalse(result["ok"])
                            self.assertIn("already exists", result["error"])
                    self.assertEqual(post("write", b"saved"), (200, {"ok": True}))
                    self.assertEqual(path.read_bytes(), b"saved")
                finally:
                    server.terminate()


if __name__ == "__main__":
    unittest.main()
