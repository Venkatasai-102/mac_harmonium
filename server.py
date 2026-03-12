#!/usr/bin/env python3
"""Local server that reads the MacBook lid angle sensor and serves it to the HTML page."""

import http.server
import json
import os
import subprocess
import sys

PORT = 8420
DIR = os.path.dirname(os.path.abspath(__file__))
BINARY = os.path.join(DIR, "lidangle")
SOURCE = os.path.join(DIR, "lidangle.c")


def compile_sensor():
    if os.path.exists(BINARY) and os.path.getmtime(BINARY) >= os.path.getmtime(SOURCE):
        return True
    print("Compiling lid angle sensor binary...")
    result = subprocess.run(
        ["clang", "-o", BINARY, SOURCE, "-framework", "IOKit", "-framework", "CoreFoundation"],
        capture_output=True, text=True,
    )
    if result.returncode != 0:
        print(f"Compilation failed:\n{result.stderr}", file=sys.stderr)
        return False
    print("Compilation successful.")
    return True


def read_angle():
    try:
        result = subprocess.run(
            [BINARY, "--json"], capture_output=True, text=True, timeout=5
        )
        return json.loads(result.stdout)
    except (subprocess.TimeoutExpired, json.JSONDecodeError, FileNotFoundError) as e:
        return {"error": str(e), "angle": -1, "status": "error"}


class Handler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=DIR, **kwargs)

    def do_GET(self):
        if self.path == "/api/angle":
            data = read_angle()
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Access-Control-Allow-Origin", "*")
            self.end_headers()
            self.wfile.write(json.dumps(data).encode())
        else:
            super().do_GET()

    def log_message(self, format, *args):
        if "/api/angle" not in str(args):
            super().log_message(format, *args)


if __name__ == "__main__":
    if not compile_sensor():
        sys.exit(1)

    print(f"\n  Lid Angle Sensor Server")
    print(f"  Open http://localhost:{PORT} in your browser\n")

    with http.server.HTTPServer(("", PORT), Handler) as httpd:
        try:
            httpd.serve_forever()
        except KeyboardInterrupt:
            print("\nShutting down.")
