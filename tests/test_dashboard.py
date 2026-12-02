"""Exercise the local HTTP contract with the actual C++ simulator, not a JS mock."""

import http.client
import json
from pathlib import Path
import tempfile
import threading
import unittest
from urllib.parse import urlencode

from scripts.run_dashboard import DashboardServer, Engine, build_simulator


class DashboardTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.directory = tempfile.TemporaryDirectory(prefix="agridry-http-test-")
        cls.binary = Path(cls.directory.name) / "simulator"
        build_simulator(cls.binary)

    @classmethod
    def tearDownClass(cls):
        cls.directory.cleanup()

    def setUp(self):
        self.engine = Engine(self.binary)
        self.server = DashboardServer(("127.0.0.1", 0), self.engine, "1" * 32)
        self.port = self.server.server_address[1]
        self.worker = threading.Thread(target=self.server.serve_forever, kwargs={"poll_interval": .01}, daemon=True)
        self.worker.start()

    def tearDown(self):
        self.server.shutdown()
        self.server.server_close()
        self.worker.join(timeout=2)
        self.engine.close()

    def request(self, method, path, body=None, *, token=True, headers=None):
        connection = http.client.HTTPConnection("127.0.0.1", self.port, timeout=5)
        request_headers = dict(headers or {})
        if token:
            request_headers["X-AgriDry-Token"] = self.server.control_token
        if isinstance(body, dict):
            body = urlencode(body)
        if method == "POST" and "Content-Type" not in request_headers:
            request_headers["Content-Type"] = "application/x-www-form-urlencoded"
        try:
            connection.request(method, path, body, request_headers)
            response = connection.getresponse()
            data = response.read()
            content_type = response.getheader("Content-Type", "")
            parsed = json.loads(data) if content_type.startswith("application/json") else data.decode()
            return response.status, parsed, dict(response.getheaders())
        finally:
            connection.close()

    def action(self, action, **fields):
        code, data, _ = self.request("POST", "/api/action", {"action": action, **fields})
        self.assertEqual(code, 200, data)
        self.assertTrue(data["accepted"])

    def test_assets_and_status_are_self_contained_and_disarmed(self):
        for path, mime in (("/", "text/html"), ("/styles.css", "text/css"), ("/app.js", "text/javascript")):
            code, data, headers = self.request("GET", path, token=False)
            self.assertEqual(code, 200)
            self.assertTrue(headers["Content-Type"].startswith(mime))
            self.assertEqual(headers["Cache-Control"], "no-store")
            self.assertTrue(data)
        code, status, _ = self.request("GET", "/api/status", token=False)
        self.assertEqual(code, 200)
        self.assertEqual(status["profile"], "desktop_demo")
        self.assertEqual(status["state"], "setup")
        self.assertEqual(status["scale"]["grams"], 1000)
        self.assertTrue(status["safety"]["ready"])
        self.assertFalse(status["actuators"]["outputs_enabled"])

    def test_virtual_token_route_is_explicit_and_not_in_firmware(self):
        _, data, _ = self.request("GET", "/api/demo-token", token=False)
        self.assertTrue(data["virtual_only"])
        self.assertEqual(data["token"], self.server.control_token)
        from scripts.common import ROOT
        firmware = (ROOT / "src/agridry/full/network.cpp").read_text()
        self.assertNotIn('/api/demo-token', firmware)
        self.assertNotIn('server.on("/api/demo"', firmware)

    def test_mutations_need_post_token_and_matching_origin(self):
        for path in ("/api/action", "/api/time", "/api/demo"):
            self.assertEqual(self.request("GET", path)[0], 405)
            self.assertEqual(self.request("POST", path, {"action": "start"}, token=False)[0], 403)
        code, _, _ = self.request("POST", "/api/action", {"action": "start"},
                                  headers={"Origin": "https://untrusted.example"})
        self.assertEqual(code, 403)
        self.assertEqual(self.request("OPTIONS", "/api/action")[0], 405)
        self.assertEqual(self.engine.command("status")["state"], "setup")
        self.assertEqual(self.request("POST", "/api/action", {"action": "start"},
                                     headers={"Origin": f"http://127.0.0.1:{self.port}"})[0], 200)

    def test_strict_numeric_arity_duplicate_and_body_checks(self):
        bad = ["action=configure&a=55&b=11&c=NaN", "action=temperature&a=inf", "action=continue&a=1e999",
               "action=temperature&a=40oops", "action=start&a=1", "action=start&action=finish",
               "action=configure&a=55&b=11", "action=temperature&a=40%0Aaction+start", "action=unknown", "x=y"]
        for body in bad:
            with self.subTest(body=body):
                self.assertEqual(self.request("POST", "/api/action", body)[0], 400)
        self.assertEqual(self.request("POST", "/api/action", "x=" + "1" * 300)[0], 413)
        self.assertEqual(self.request("POST", "/api/action", '{"action":"start"}',
                                     headers={"Content-Type": "application/json"})[0], 415)
        self.assertEqual(self.engine.command("status")["state"], "setup")

    def test_door_pause_requires_deliberate_resume(self):
        self.action("start")
        self.assertEqual(self.request("POST", "/api/demo", {"scenario": "door_open"})[0], 200)
        self.assertEqual(self.engine.command("status")["state"], "paused")
        self.assertEqual(self.request("POST", "/api/action", {"action": "resume"})[0], 409)
        self.request("POST", "/api/demo", {"scenario": "restore"})
        self.assertEqual(self.engine.command("status")["state"], "paused")
        self.action("resume")
        self.assertEqual(self.engine.command("status")["state"], "drying")

    def test_fault_reset_does_not_auto_heat_or_resume(self):
        self.action("start")
        self.request("POST", "/api/demo", {"scenario": "overheat"})
        status = self.engine.command("status")
        self.assertEqual(status["fault"], "over_temperature")
        self.assertTrue(status["alarm"])
        self.assertEqual(self.request("POST", "/api/action", {"action": "reset_fault"})[0], 409)
        self.request("POST", "/api/demo", {"scenario": "restore"})
        self.assertEqual(self.engine.command("status")["state"], "fault")
        self.action("reset_fault")
        status = self.engine.command("status")
        self.assertEqual(status["state"], "paused")
        self.assertEqual(status["actuators"]["heater_applied_pct"], 0)
        self.action("resume")

    def test_target_continue_finish_new_batch_and_csv(self):
        self.action("start")
        self.request("POST", "/api/demo", {"scenario": "advance"})
        status = self.engine.command("status")
        self.assertEqual(status["state"], "target_reached")
        self.assertTrue(status["batch"]["estimate_only"])
        self.action("continue", a="10")
        self.assertEqual(self.engine.command("status")["state"], "drying")
        self.action("finish")
        code, csv, headers = self.request("GET", "/api/log.csv", token=False)
        self.assertEqual(code, 200)
        self.assertIn("attachment", headers["Content-Disposition"])
        self.assertIn("estimated_moisture_pct", csv)
        self.assertGreater(len(csv.splitlines()), 2)
        _, history, _ = self.request("GET", "/api/history", token=False)
        self.assertTrue(history["records"])
        self.action("new_batch")
        self.assertEqual(self.engine.command("status")["state"], "setup")
        self.assertEqual(self.engine.command("history")["records"], [])

    def test_clock_range_and_no_static_path_traversal(self):
        for value in ("0", "nan", "1704067199", "4102444800", "2026abc"):
            self.assertEqual(self.request("POST", "/api/time", {"utc": value})[0], 400)
        self.assertEqual(self.request("POST", "/api/time", {"utc": "1796217600"})[0], 200)
        self.assertEqual(self.engine.command("status")["utc"], 1796217600)
        for path in ("/../LICENSE", "/%2e%2e/LICENSE", "/src/agridry/full/network_secrets.h"):
            self.assertEqual(self.request("GET", path, token=False)[0], 404)


if __name__ == "__main__":
    unittest.main()
