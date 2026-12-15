"""Run with python3. Requires g++, curl development headers and loopback."""
import http.server
import pathlib
import subprocess
import tempfile
import threading
import time

class Fixture(http.server.BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_HEAD(self):
        time.sleep(0.2)
        self.send_response(200)
        self.end_headers()

    def do_GET(self):
        if self.path == "/ring.ts":
            payload = bytes(range(251)) * 4101
            self.send_response(200)
            self.send_header("Content-Length", str(len(payload)))
            self.end_headers()
            self.wfile.write(payload)
            return
        if self.path == "/drop.ts":
            self.send_response(200)
            self.send_header("Content-Length", "376")
            self.end_headers()
            self.wfile.write(bytes(188))
            self.close_connection = True
            return
        status = int(self.path[1:4])
        self.send_response(status)
        self.send_header("Content-Length", "188" if status == 200 else "0")
        if status == 302:
            self.send_header("Location", "/200.ts")
        self.end_headers()
        if status == 200:
            self.wfile.write(bytes(188))

def main():
    tests = pathlib.Path(__file__).resolve().parent
    xbox = tests.parents[2] / "Platform/Xbox360"
    with tempfile.TemporaryDirectory() as folder:
        exe = pathlib.Path(folder) / "reader"
        subprocess.run(["g++", "-std=c++17", "-I", xbox, "-I", tests.parent / "core",
                        tests / "test_remote_reader.cpp", xbox / "MediaUrl.cpp",
                        "-lcurl", "-o", exe], check=True)
        with http.server.HTTPServer(("127.0.0.1", 0), Fixture) as server:
            thread = threading.Thread(target=server.serve_forever, daemon=True)
            thread.start()
            try:
                subprocess.run([exe, f"http://127.0.0.1:{server.server_port}", folder + "/"],
                               timeout=25, check=True)
            finally:
                server.shutdown()
                thread.join()

if __name__ == "__main__":
    main()
