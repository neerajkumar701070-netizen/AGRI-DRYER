#!/usr/bin/env python3
"""Run the offline dashboard against the actual portable C++ control core. No physical I/O."""

import argparse
import hmac
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import math
from pathlib import Path
import re
import secrets
import subprocess
import tempfile
import threading
import time
from urllib.parse import parse_qs, urlsplit

try:
    from .common import FULL_CORE, ROOT, compile_cpp
except ImportError:
    from common import FULL_CORE, ROOT, compile_cpp

ACTION_ARGS = {name: 0 for name in ("start", "pause", "resume", "finish", "new_batch", "tare", "reset_fault", "silence")}
ACTION_ARGS.update({"configure": 3, "continue": 1, "temperature": 1, "calibrate": 1})
SCENARIOS = {"door_open", "overheat", "sensor_loss", "restore", "advance"}
NUMBER = re.compile(r"-?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?\Z")


class Engine:
    def __init__(self, executable):
        self.process = subprocess.Popen([str(executable)], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                        text=True, bufsize=1, cwd=ROOT)
        self.lock = threading.RLock()
        self.closed = threading.Event()
        self.last_tick = time.monotonic()
        self.worker = None

    def command(self, command):
        if "\n" in command or "\r" in command or len(command) > 256:
            raise ValueError("invalid simulator command")
        with self.lock:
            self.process.stdin.write(command + "\n")
            self.process.stdin.flush()
            line = self.process.stdout.readline()
            if not line:
                raise RuntimeError("portable simulator stopped")
            result = json.loads(line, parse_constant=lambda value: (_ for _ in ()).throw(ValueError(value)))
            return result

    def start(self):
        def worker():
            while not self.closed.wait(0.1):
                with self.lock:
                    now = time.monotonic()
                    milliseconds = min(5000, int((now - self.last_tick) * 1000))
                    self.last_tick = now
                    try:
                        self.command(f"advance {milliseconds}")
                    except (OSError, ValueError, RuntimeError):
                        self.closed.set()
        self.worker = threading.Thread(target=worker, name="Virtual control loop", daemon=True)
        self.worker.start()

    def close(self):
        self.closed.set()
        if self.worker:
            self.worker.join(timeout=2)
        with self.lock:
            if self.process.poll() is None:
                self.process.stdin.write("quit\n")
                self.process.stdin.flush()
                try:
                    self.process.wait(timeout=2)
                except subprocess.TimeoutExpired:
                    self.process.kill()
                    self.process.wait()
            self.process.stdin.close()
            self.process.stdout.close()


def build_simulator(output):
    compile_cpp(output, [ROOT / "demo/full_simulator.cpp", *FULL_CORE],
                ["-I", str(ROOT / "src/agridry/full")])


class DashboardServer(ThreadingHTTPServer):
    daemon_threads = True

    def __init__(self, address, engine, token=None):
        self.engine = engine
        self.control_token = token or secrets.token_hex(16)
        super().__init__(address, DashboardHandler)


class DashboardHandler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def setup(self):
        super().setup()
        self.connection.settimeout(5)

    def log_message(self, format, *args):
        # No request bodies, tokens, passwords or query strings are recorded.
        pass

    def respond(self, code, body, content_type="application/json; charset=utf-8"):
        if isinstance(body, (dict, list)):
            body = json.dumps(body, allow_nan=False, separators=(",", ":"))
        if isinstance(body, str):
            body = body.encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("Referrer-Policy", "no-referrer")
        if content_type.startswith("text/csv"):
            self.send_header("Content-Disposition", 'attachment; filename="agridry-session.csv"')
        self.end_headers()
        self.wfile.write(body)

    def reject(self, code, message):
        self.respond(code, {"accepted": False, "message": message})

    def do_GET(self):
        path = urlsplit(self.path).path
        assets = {"/": ("web/index.html", "text/html; charset=utf-8"),
                  "/styles.css": ("web/styles.css", "text/css; charset=utf-8"),
                  "/app.js": ("web/app.js", "text/javascript; charset=utf-8")}
        try:
            if path in assets:
                filename, mime = assets[path]
                self.respond(200, (ROOT / filename).read_bytes(), mime)
            elif path == "/api/status":
                self.respond(200, self.server.engine.command("status"))
            elif path == "/api/history":
                self.respond(200, self.server.engine.command("history"))
            elif path == "/api/log.csv":
                self.respond(200, self.server.engine.command("csv")["csv"], "text/csv; charset=utf-8")
            elif path == "/api/demo-token":
                # INTENTIONALLY DESKTOP-ONLY. There is no corresponding device firmware route.
                self.respond(200, {"token": self.server.control_token, "virtual_only": True})
            elif path in ("/api/action", "/api/time", "/api/demo"):
                self.reject(405, "Use POST for control actions.")
            else:
                self.reject(404, "Route not found.")
        except (OSError, RuntimeError, ValueError):
            self.reject(503, "The virtual controller is unavailable.")

    def do_OPTIONS(self):
        self.reject(405, "Cross-origin control is not supported.")

    def do_POST(self):
        path = urlsplit(self.path).path
        if path not in ("/api/action", "/api/time", "/api/demo"):
            self.reject(404, "Route not found.")
            return
        supplied = self.headers.get("X-AgriDry-Token", "")
        if not re.fullmatch(r"[a-f0-9]{32}", supplied) or not hmac.compare_digest(supplied, self.server.control_token):
            self.reject(403, "A valid boot-session control token is required.")
            self.close_connection = True
            return
        origin = self.headers.get("Origin")
        if origin:
            parsed = urlsplit(origin)
            if parsed.scheme not in ("http", "https") or parsed.netloc != self.headers.get("Host") or parsed.path not in ("", "/"):
                self.reject(403, "Cross-origin control is not allowed.")
                self.close_connection = True
                return
        try:
            length = int(self.headers.get("Content-Length", "0"))
            if not 0 < length <= 256:
                self.reject(413, "Control body must be between 1 and 256 bytes.")
                self.close_connection = True
                return
            if not self.headers.get("Content-Type", "").startswith("application/x-www-form-urlencoded"):
                self.reject(415, "Use form-encoded control parameters.")
                self.close_connection = True
                return
            body = self.rfile.read(length)
            if len(body) != length:
                raise ValueError("incomplete body")
            fields = parse_qs(body.decode("ascii"), keep_blank_values=True, strict_parsing=True, max_num_fields=4)
            if any(len(values) != 1 or len(values[0]) > 48 for values in fields.values()):
                raise ValueError("duplicate or oversized parameter")
            fields = {name: values[0] for name, values in fields.items()}
            if path == "/api/action":
                action = fields.get("action")
                if action not in ACTION_ARGS:
                    raise ValueError("unknown action")
                names = ["a", "b", "c"][:ACTION_ARGS[action]]
                if set(fields) != {"action", *names}:
                    raise ValueError("unexpected or missing parameter")
                arguments = [fields[name] for name in names]
                if any(not NUMBER.fullmatch(value) or not math.isfinite(float(value)) for value in arguments):
                    raise ValueError("finite numeric parameters required")
                result = self.server.engine.command(" ".join(["action", action, *arguments]))
            elif path == "/api/time":
                if set(fields) != {"utc"} or not fields["utc"].isdigit() or not 1704067200 <= int(fields["utc"]) <= 4102444799:
                    raise ValueError("UTC epoch must be between 2024 and 2099")
                result = self.server.engine.command("clock " + fields["utc"])
            else:
                if set(fields) != {"scenario"} or fields["scenario"] not in SCENARIOS:
                    raise ValueError("unknown demo scenario")
                result = self.server.engine.command("scenario " + fields["scenario"])
            self.respond(200 if result.get("accepted") else 409, result)
        except (ValueError, UnicodeError, OverflowError) as error:
            self.close_connection = True
            self.reject(400, str(error))
        except (OSError, RuntimeError):
            self.reject(503, "The virtual controller is unavailable.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", default="0.0.0.0")
    parser.add_argument("--port", type=int, default=8080)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="agridry-dashboard-") as directory:
        binary = Path(directory) / "simulator"
        build_simulator(binary)
        engine = Engine(binary)
        server = DashboardServer((args.host, args.port), engine)
        engine.start()
        print(f"AgriDry virtual dashboard listening on {args.host}:{args.port}", flush=True)
        print("Synthetic sensors only. Use 'Enable demo controls' in the page; no real hardware can be affected.", flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass
        finally:
            server.server_close()
            engine.close()


if __name__ == "__main__":
    main()
