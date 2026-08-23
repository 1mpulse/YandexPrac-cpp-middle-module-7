#!/usr/bin/env python3

import http.server
import os
import subprocess
import sys
import threading
import time


content = b"Hello from Python server!"


class Handler(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        self.send_response(200)
        self.send_header("Content-Length", str(len(content)))
        self.end_headers()
        self.wfile.write(content)


server = http.server.HTTPServer(("127.0.0.1", 8000), Handler)
threading.Thread(target=server.serve_forever, daemon=True).start()

proxy = subprocess.Popen([sys.argv[1], "5555"])
time.sleep(1)

environment = os.environ.copy()
environment["no_proxy"] = ""
environment["NO_PROXY"] = ""

try:
    result = subprocess.run([
        sys.argv[2],
        "-qO-",
        "-e", "use_proxy=yes",
        "-e", "http_proxy=http://127.0.0.1:5555",
        "http://127.0.0.1:8000/",
    ], check=True, capture_output=True, env=environment)

    assert result.stdout == content
finally:
    proxy.terminate()
    proxy.wait()
    server.shutdown()
    server.server_close()
