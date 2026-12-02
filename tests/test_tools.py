import io
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

from scripts.common import ROOT
from tools import export_arduino
from tools.telemetry import FIELDS, iter_records, validate
from tools.telemetry_to_csv import convert


class TelemetryTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.fixture = ROOT / "demo/sample-telemetry.jsonl"
        cls.lines = cls.fixture.read_text(encoding="utf-8").splitlines()
        cls.healthy = json.loads(cls.lines[1])

    def test_sample_log(self):
        records = list(iter_records(io.StringIO("\n".join(self.lines))))
        self.assertEqual(len(records), 11)
        self.assertEqual(records[-1]["fault"], "stale_sensor")
        self.assertTrue(any(row["fault"] == "over_temperature" for row in records))
        self.assertTrue(all(not row["outputs_enabled"] for row in records))

    def test_missing_and_extra_fields(self):
        for record in (dict(self.healthy, bean_moisture_pct=11.5),
                       {k: v for k, v in self.healthy.items() if k != "sensor_ok"}):
            with self.subTest(record=record), self.assertRaises(ValueError):
                validate(record)

    def test_type_and_range_errors(self):
        cases = (("uptime_ms", -1), ("uptime_ms", True), ("uptime_ms", 0x100000000),
                 ("sensor_age_ms", -1), ("sensor_age_ms", False), ("sensor_age_ms", None),
                 ("chamber_c", float("nan")), ("ambient_c", float("inf")),
                 ("ambient_c", 10 ** 400), ("ambient_c", True), ("ambient_c", None),
                 ("chamber_rh_pct", 101), ("ambient_c", -21), ("sensor_ok", 1),
                 ("fan_output", "false"), ("sensor_mode", "random"), ("fault", []))
        for field, value in cases:
            with self.subTest(field=field, value=value), self.assertRaises(ValueError):
                validate(dict(self.healthy, **{field: value}))

    def test_simulation_cannot_arm_outputs(self):
        with self.assertRaisesRegex(ValueError, "simulated"):
            validate(dict(self.healthy, outputs_enabled=True, fan_output=True))

    def test_output_requests_must_be_consistent(self):
        for changes in ({"fan_output": True}, {"heater_requested": True},
                        {"state": "idle"}, {"state": "fault"},
                        {"fault": "stale_sensor"}):
            with self.subTest(changes=changes), self.assertRaises(ValueError):
                validate(dict(self.healthy, **changes))

    def test_hardware_output_intent_is_accepted(self):
        record = dict(self.healthy, sensor_mode="hardware", outputs_enabled=True, fan_output=True)
        self.assertIs(validate(record), record)

    def test_nonfinite_sensor_diagnostic_can_be_null(self):
        record = dict(self.healthy, state="fault", fault="invalid_sensor", sensor_ok=False,
                      chamber_c=None)
        self.assertEqual(validate(record)["chamber_c"], None)

    def test_duplicate_keys_and_json_constants_are_rejected(self):
        raw = self.lines[1]
        for line in (raw.replace('"uptime_ms":2500', '"uptime_ms":0,"uptime_ms":2500'),
                     raw.replace('"chamber_c":34.00', '"chamber_c":NaN'), "[]", "not json"):
            with self.subTest(line=line), self.assertRaises(ValueError):
                list(iter_records(io.StringIO(line)))

    def test_error_contains_physical_line_number(self):
        with self.assertRaisesRegex(ValueError, "line 3"):
            list(iter_records(io.StringIO(self.lines[0] + "\n\ninvalid")))

    def test_mixed_log(self):
        log = '{"type":"boot"}\n' + self.lines[1] + '\n{"type":"ack","accepted":true}\n'
        self.assertEqual(len(list(iter_records(io.StringIO(log), mixed=True))), 1)
        with self.assertRaises(ValueError):
            list(iter_records(io.StringIO(log)))

    def test_validator_cli_and_stdin(self):
        for source, text in ((str(self.fixture), None), ("-", "\n".join(self.lines))):
            result = subprocess.run([sys.executable, str(ROOT / "tools/validate_telemetry.py"), source],
                                    input=text, capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn("11 telemetry", result.stdout)
        result = subprocess.run([sys.executable, str(ROOT / "tools/validate_telemetry.py"), "-"],
                                input="", capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)

    def test_csv_export_and_overwrite_protection(self):
        with tempfile.TemporaryDirectory() as directory:
            target = Path(directory) / "demo.csv"
            self.assertEqual(convert(self.fixture, target), 11)
            self.assertEqual(target.read_text().splitlines()[0], ",".join(FIELDS))
            original = target.read_bytes()
            with self.assertRaises(FileExistsError):
                convert(self.fixture, target)
            self.assertEqual(target.read_bytes(), original)
            with self.assertRaises(ValueError):
                convert(self.fixture, self.fixture)

    def test_csv_removes_partial_output_on_bad_input(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "bad.jsonl"
            source.write_text(self.lines[0] + "\ninvalid", encoding="utf-8")
            target = Path(directory) / "result.csv"
            with self.assertRaises(ValueError):
                convert(source, target)
            self.assertFalse(target.exists())

    def test_csv_rejects_empty_input(self):
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "empty.jsonl"
            source.write_text("", encoding="utf-8")
            target = Path(directory) / "result.csv"
            with self.assertRaises(ValueError):
                convert(source, target)
            self.assertFalse(target.exists())


class ArduinoExportTests(unittest.TestCase):
    def test_export_contains_the_shared_sources_and_a_single_entry_point(self):
        with tempfile.TemporaryDirectory() as directory:
            destination = Path(directory) / "AGRI_DRYER"
            sketch = export_arduino.export_sketch(destination)
            self.assertTrue(sketch.is_file())
            self.assertIn("void setup()", sketch.read_text())
            self.assertIn("#include <Arduino.h>", sketch.read_text())
            self.assertTrue((destination / "src/agridry/firmware.cpp").is_file())
            self.assertEqual((destination / "src/agridry/controller.cpp").read_bytes(),
                             (ROOT / "src/agridry/controller.cpp").read_bytes())
            self.assertFalse((destination / "src/main.cpp").exists())
            self.assertFalse((destination / "src/agridry/local_config.h").exists())
            self.assertTrue((destination / "LICENSE").is_file())

    def test_export_refuses_to_replace_existing_paths(self):
        with tempfile.TemporaryDirectory() as directory:
            destination = Path(directory) / "Existing"
            destination.mkdir()
            marker = destination / "keep.txt"
            marker.write_text("keep")
            with self.assertRaises(FileExistsError):
                export_arduino.export_sketch(destination)
            self.assertEqual(marker.read_text(), "keep")

    def test_export_refuses_invalid_sketch_identifiers(self):
        with tempfile.TemporaryDirectory() as directory:
            for name in ("bad-name", "9Sketch", "long" * 20):
                with self.subTest(name=name), self.assertRaises(ValueError):
                    export_arduino.export_sketch(Path(directory) / name)

    def test_live_device_config_is_not_exported(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory) / "fake_repo"
            shared = root / "src/agridry"
            shared.mkdir(parents=True)
            (shared / "local_config.h").write_text("private device settings")
            (shared / "firmware.h").write_text("// maintained source")
            (root / "LICENSE").write_text("rights reserved")
            destination = Path(directory) / "Sketch"
            with patch.object(export_arduino, "ROOT", root):
                export_arduino.export_sketch(destination)
            self.assertTrue((destination / "src/agridry/firmware.h").exists())
            self.assertFalse((destination / "src/agridry/local_config.h").exists())


if __name__ == "__main__":
    unittest.main()
