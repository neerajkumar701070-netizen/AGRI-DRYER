"""Compile-time interlocks and host-double firmware integration checks."""

import os
from pathlib import Path
import shlex
import subprocess
import tempfile
import unittest

from scripts.common import CORE, ROOT, compile_cpp

BOARDS = {
    "esp8266": ["-DARDUINO_ARCH_ESP8266", "-DAGRIDRY_CHAMBER_SENSOR_PIN=4",
                "-DAGRIDRY_AMBIENT_SENSOR_PIN=12", "-DAGRIDRY_FAN_PIN=5", "-DAGRIDRY_HEATER_PIN=14"],
    "esp32s3": ["-DARDUINO_ARCH_ESP32", "-DCONFIG_IDF_TARGET_ESP32S3",
                "-DAGRIDRY_CHAMBER_SENSOR_PIN=4", "-DAGRIDRY_AMBIENT_SENSOR_PIN=5",
                "-DAGRIDRY_FAN_PIN=6", "-DAGRIDRY_HEATER_PIN=7"],
}


class FirmwareBuildTests(unittest.TestCase):
    def test_board_profiles_with_host_doubles(self):
        modes = {
            "simulated": [],
            "real_sensors_disarmed": ["-DAGRIDRY_SIMULATED_SENSORS=0"],
            "active_high_drivers": ["-DAGRIDRY_SIMULATED_SENSORS=0", "-DAGRIDRY_ENABLE_OUTPUTS=1",
                                    "-DAGRIDRY_ENABLE_HEATER=1"],
            "active_low_drivers": ["-DAGRIDRY_SIMULATED_SENSORS=0", "-DAGRIDRY_ENABLE_OUTPUTS=1",
                                   "-DAGRIDRY_ENABLE_HEATER=1", "-DAGRIDRY_FAN_ACTIVE_HIGH=0",
                                   "-DAGRIDRY_HEATER_ACTIVE_HIGH=0"],
        }
        for board, board_flags in BOARDS.items():
            for mode, mode_flags in modes.items():
                with self.subTest(board=board, mode=mode), tempfile.TemporaryDirectory() as directory:
                    binary = Path(directory) / "firmware-test"
                    compile_cpp(binary, [ROOT / "tests/firmware_test.cpp", ROOT / "src/main.cpp",
                                         ROOT / "src/agridry/firmware.cpp", *CORE],
                                ["-I", str(ROOT / "tests/stubs"), "-DAGRIDRY_IGNORE_LOCAL_CONFIG=1",
                                 *board_flags, *mode_flags])
                    result = subprocess.run([str(binary)], capture_output=True, text=True)
                    self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def _compile_config(self, flags):
        compiler = shlex.split(os.environ.get("CXX", "g++"))
        return subprocess.run(
            [*compiler, "-std=c++11", "-I", str(ROOT / "src/agridry"),
             "-DAGRIDRY_IGNORE_LOCAL_CONFIG=1", *flags, "-x", "c++", "-fsyntax-only", "-"],
            input='#include "config.h"\n', text=True, capture_output=True)

    def test_default_boards_compile_without_pin_assignments(self):
        for board, flags in BOARDS.items():
            architecture = [flag for flag in flags if "AGRIDRY_" not in flag]
            with self.subTest(board=board):
                result = self._compile_config(architecture)
                self.assertEqual(result.returncode, 0, result.stderr)

    def test_unsafe_configurations_fail_to_compile(self):
        cases = {
            "outputs_with_simulated_sensors": ["-DAGRIDRY_ENABLE_OUTPUTS=1"],
            "heater_without_outputs": ["-DAGRIDRY_ENABLE_HEATER=1"],
            "real_sensors_without_pins": ["-DAGRIDRY_SIMULATED_SENSORS=0"],
            "same_sensor_gpio": ["-DAGRIDRY_SIMULATED_SENSORS=0", "-DAGRIDRY_CHAMBER_SENSOR_PIN=4",
                                 "-DAGRIDRY_AMBIENT_SENSOR_PIN=4"],
            "flash_gpio": ["-DAGRIDRY_SIMULATED_SENSORS=0", "-DAGRIDRY_CHAMBER_SENSOR_PIN=6",
                           "-DAGRIDRY_AMBIENT_SENSOR_PIN=12"],
            "fan_sensor_collision": ["-DAGRIDRY_SIMULATED_SENSORS=0", "-DAGRIDRY_CHAMBER_SENSOR_PIN=4",
                                     "-DAGRIDRY_AMBIENT_SENSOR_PIN=12", "-DAGRIDRY_FAN_PIN=4",
                                     "-DAGRIDRY_ENABLE_OUTPUTS=1"],
            "heater_fan_collision": ["-DAGRIDRY_SIMULATED_SENSORS=0", "-DAGRIDRY_CHAMBER_SENSOR_PIN=4",
                                     "-DAGRIDRY_AMBIENT_SENSOR_PIN=12", "-DAGRIDRY_FAN_PIN=5",
                                     "-DAGRIDRY_HEATER_PIN=5", "-DAGRIDRY_ENABLE_OUTPUTS=1",
                                     "-DAGRIDRY_ENABLE_HEATER=1"],
            "invalid_boolean": ["-DAGRIDRY_ENABLE_OUTPUTS=2"],
            "invalid_polarity": ["-DAGRIDRY_FAN_ACTIVE_HIGH=3"],
            "timeout_shorter_than_sampling": ["-DAGRIDRY_SENSOR_TIMEOUT_MS=1"],
            "timeout_integer_wrap": ["-DAGRIDRY_SENSOR_TIMEOUT_MS=4294977296UL"],
            "run_time_integer_wrap": ["-DAGRIDRY_MAXIMUM_RUN_MS=4294977296UL"],
            "zero_run_time": ["-DAGRIDRY_MAXIMUM_RUN_MS=0"],
        }
        for name, flags in cases.items():
            with self.subTest(name=name):
                result = self._compile_config(["-DARDUINO_ARCH_ESP8266", *flags])
                self.assertNotEqual(result.returncode, 0, f"unsafe config compiled: {name}")

    def test_unsupported_board_fails_to_compile(self):
        result = self._compile_config(["-DARDUINO_ARCH_ESP32"])
        self.assertNotEqual(result.returncode, 0)


class FullProfileGuardTests(unittest.TestCase):
    def compile(self, flags):
        compiler = shlex.split(os.environ.get("CXX", "g++"))
        return subprocess.run([*compiler, "-std=c++11", "-fsyntax-only", "-x", "c++", "-",
                               "-I", str(ROOT / "src/agridry/full"), "-DAGRIDRY_IGNORE_LOCAL_CONFIG=1", *flags],
                              input='#include "config.h"\n', text=True, capture_output=True)

    def test_full_defaults_and_disarmed_hardware(self):
        for board in (["-DARDUINO_ARCH_ESP8266"], ["-DARDUINO_ARCH_ESP32", "-DCONFIG_IDF_TARGET_ESP32S3"]):
            for mode in ([], ["-DAGRIDRY_FULL_HARDWARE=1", "-DAGRIDRY_ACK_BOOTSTRAP_PINS=1"]):
                with self.subTest(board=board, mode=mode):
                    result = self.compile([*board, *mode])
                    self.assertEqual(result.returncode, 0, result.stderr)

    def test_full_unsafe_modes_and_bus_collisions_are_rejected(self):
        cases = (["-DAGRIDRY_FULL_OUTPUTS=1"], ["-DAGRIDRY_FULL_HEATER=1"],
                 ["-DAGRIDRY_FULL_HARDWARE=1"], ["-DAGRIDRY_FULL_HARDWARE=2"],
                 ["-DAGRIDRY_FULL_OUTPUTS=2"], ["-DAGRIDRY_FULL_HEATER=-1"],
                 ["-DAGRIDRY_FULL_NETWORK=2"], ["-DAGRIDRY_ACK_BOOTSTRAP_PINS=2"], ["-DAGRIDRY_PCF_IO_ADDRESS=0x20"],
                 ["-DAGRIDRY_PCF_KEYPAD_ADDRESS=0x57"], ["-DAGRIDRY_EEPROM_ADDRESS=0x68"])
        for flags in cases:
            with self.subTest(flags=flags):
                self.assertNotEqual(self.compile(["-DARDUINO_ARCH_ESP8266", *flags]).returncode, 0)
        self.assertNotEqual(self.compile(["-DARDUINO_ARCH_ESP32"]).returncode, 0)


if __name__ == "__main__":
    unittest.main()
