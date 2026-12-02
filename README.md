# AGRI-DRYER · AgriDry

**A smart solar-dryer prototype for agricultural research, built for ESP8266 and ESP32-S3.**

AgriDry combines solar drying, chamber/ambient sensing, and responsive ventilation to explore
more reliable agricultural drying. The initial research application is freshly harvested,
unroasted coffee; the longer-term goal is an affordable, configurable platform for farmers.

> **Prototype, not a production or food-safety controller.** This repository now contains a
> working firmware **starter**, not field-validated drying equipment. It boots with simulated
> sensors and **physical outputs disabled**. Do not connect a powered heater or motor until
> you have reviewed the [hardware guidance](docs/hardware.md) and
> [commissioning checklist](production/commissioning.md).

## What is implemented

- Shared Arduino firmware for **ESP8266 NodeMCU** and **ESP32-S3 DevKitC-1**.
- Simulated-sensor mode, plus a real-sensor adapter for **two DHT22s**.
- Temperature hysteresis and humidity-aware ventilation using an approximate inside/outside
  absolute-humidity difference, rather than comparing relative humidity alone.
- Explicit `idle`, `running`, and latched `fault` states; invalid/stale readings,
  over-temperature, and run-time limits inhibit heat and request cooling.
- Optional auxiliary-heater logic, **disabled by default**, with a fan/heat interlock.
- Serial commands, bounded JSONL telemetry, a reproducible desktop demo, a CSV exporter,
  an Arduino IDE exporter, and automated tests/firmware-build CI.

### What is not implemented

No Wi-Fi service, cloud dashboard, MQTT, OTA, calibrated crop-moisture measurement, predictive
model, or automatic drying-completion detector is included. Serial telemetry is the current
monitoring interface. The example thresholds are **not a validated coffee drying recipe**.

The original research objective of approximately **11.5% bean moisture (wet basis)** remains
a calibration goal, not a measured firmware value. Air humidity cannot establish bean moisture
or safe storage by itself. A session time limit produces a **fault**, never a claim that the
crop is dry. See the [project vision](docs/project-vision.md) and [roadmap](future/README.md).

## Try it without hardware

Requirements: Python **3.9+** and a C++11 compiler (`g++`, or set `CXX=clang++`). No Python
packages or sensor libraries are needed for this desktop path.

```sh
python3 scripts/check.py
python3 scripts/run_demo.py
python3 tools/validate_telemetry.py demo/sample-telemetry.jsonl
mkdir -p demo/out
python3 tools/telemetry_to_csv.py demo/sample-telemetry.jsonl demo/out/session.csv
```

The demo executes the same control/telemetry code as the firmware. It demonstrates hysteresis,
an over-temperature fault, an explicit reset, and a stale-sensor fault. All demonstration data
is synthetic. The CSV tool refuses to overwrite an existing file.

## Build and upload firmware

Install the [PlatformIO IDE extension](https://platformio.org/platformio-ide), or use its CLI:

```sh
python3 -m venv .venv
# Linux/macOS; on Windows use .venv\Scripts\activate instead.
. .venv/bin/activate
python -m pip install -r requirements-dev.txt

pio run -e esp8266
pio run -e esp32s3
# Choose the environment matching your actual board, then upload via USB:
pio run -e esp8266 -t upload
# Or: pio run -e esp32s3 -t upload
pio device monitor -b 115200
```

Both default environments use **simulated readings**, leave actuator GPIOs unconfigured, and
wait for an explicit `start`. Wait at least 2.5 seconds for the first sample. Send commands with
an LF/newline terminator:

```text
status
start
stop
reset
help
```

A reset only succeeds with fresh, valid, sufficiently cool readings and never restarts a
session. `stop` does not clear a fault or cancel its cooling request. To use real sensors,
follow [configuration](docs/configuration.md); do not enable outputs by simply flashing the
default build. For Arduino IDE use the [sketch-export instructions](arduino-ide/README.md).

## Repository layout

The visible folders/files from the reference screenshot are included. The project remains
**AGRI-DRYER**, not the unrelated smart-dehumidifier name in its commit descriptions.

```text
arduino-ide/        Arduino IDE export and board setup
compliance/         Prototype limitations, dependency notices, risk register
demo/               Desktop simulation and synthetic sample telemetry
docs/               Architecture, hardware, configuration, protocol, testing
future/             Planned work, clearly separated from implemented features
media/              Conceptual system diagram
production/         Disarmed hardware configuration and commissioning checklist
scripts/            Offline checks and demo runner
src/                Shared controller, sensor adapter, telemetry, firmware entry point
tools/              JSONL validation, CSV conversion, Arduino export
variants/esp32-s3/  ESP32-S3 board-specific notes
.github/workflows/  Offline tests and real ESP firmware compilation
tests/              Controller, host-adapter, compile-guard, utility and layout tests
.gitignore
ADVANCED-IDEAS.txt
CHANGELOG.md
LICENSE
README.md
platformio.ini
requirements-dev.txt
```

## Documentation

- [System architecture and safety states](docs/architecture.md)
- [Hardware and example GPIO mapping](docs/hardware.md)
- [Configuration and safe defaults](docs/configuration.md)
- [Serial commands and telemetry fields](docs/serial-protocol.md)
- [Test commands and their limitations](docs/testing.md)
- [Production-readiness checklist](production/README.md)
- [Compliance and licensing](compliance/README.md)
- [Advanced research ideas](ADVANCED-IDEAS.txt) · [Changelog](CHANGELOG.md)

## License and safety

No open-source license has been chosen by the owner; [LICENSE](LICENSE) reserves rights until
one is selected. Third-party libraries keep their own licenses. No regulatory, electrical,
food-processing, or crop-quality certification is claimed.

Never switch a motor or heater directly from a GPIO. Use an appropriately engineered driver,
independent thermal cutoff, and safe power system. Software, a DHT22, or a relay alone is not a
safety system. Validate actual crop moisture and product quality independently.

*AgriDry — turning sunlight into smarter agricultural solutions.*
