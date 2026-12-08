# AgriDry · AGRI-DRYER

### Solar-assisted coffee drying. Local instruments. Deliberate control.

[![Firmware and offline checks](https://github.com/neerajkumar701070-netizen/AGRI-DRYER/actions/workflows/ci.yml/badge.svg)](https://github.com/neerajkumar701070-netizen/AGRI-DRYER/actions/workflows/ci.yml)

A modular **ESP8266 / ESP32-S3** research controller with calibrated weighing, a complete
batch workflow, an offline-asset web dashboard, TFT/keypad operation and recoverable logs.
No cloud account, CDN, API key or JavaScript framework is required to operate the dashboard.

> **Research prototype — not validated drying equipment.** Clean builds use synthetic sensors
> and keep **heater/fan outputs OFF**. Hardware support is implemented, but has not been
> commissioned on your dryer. Use independent thermal protection and physical emergency
> isolation. All moisture values and completion targets are **mass-balance estimates**, not
> measured bean moisture, crop-quality results or food-safety certification.

## Try the full dashboard — no hardware

Requires **Python 3.9+** and a **C++11 compiler** (`g++`, or set `CXX`). No Python packages:

```sh
python3 scripts/check.py
python3 scripts/run_dashboard.py --host 0.0.0.0 --port 8080
```

Open `http://localhost:8080` **on the computer running that command**, or the provided Live
Preview when using a hosted workspace. Select **Enable demo controls**, then **Start drying**.
Try opening the door, injecting a fault, restoring readings, resetting and explicitly resuming.
**Advance 10 minutes** runs the real portable controller in accelerated virtual time.

The desktop-only demo token endpoint controls **synthetic data only**; it is deliberately
absent from device firmware. Do not expose either server to the public internet.

![AgriDry dashboard rendered in a browser with synthetic readings; outputs disarmed](media/dashboard-overview.png)

*Browser-rendered demonstration, not a photo of installed equipment or a measured drying run.*

## Included functionality

| Area | Full profile (`*-full`) |
| --- | --- |
| Batch workflow | Setup → start with locked mass → pause/resume → continuously confirmed model target → continue lower / finish → new batch |
| Weighing | HX711, empty tare, known-mass calibration, signed calibration factor, trimmed filtering, stability/disconnect/overload checks |
| Moisture model | Constant dry-matter triangle, estimated wet-basis moisture and mass-loss progress; initial moisture must be independently measured |
| ETA | Fixed-memory rolling least-squares mass-loss regression; initial heuristic is labeled, plateau/no meaningful loss returns no forecast |
| Air instruments | SHT30/SHT31 chamber primary; DHT11 chamber backup; separate outdoor DHT11; humidity-aware ventilation |
| Actuators | PI/PWM BTS7960 heater demand; L298N exhaust-fan command; second circulation fan externally powered and unmonitored |
| Interlocks | Door opening pauses; stale/invalid sensing, overload/load changes, I/O loss, over-temperature and run-time faults; physical heat additionally requires airflow proof and no-rise monitoring |
| Local operation | ILI9341 TFT, PCF8574 4×4 keypad, shared actions for keypad/serial/web, timed buzzer alarm |
| Time & storage | DS3231 + optional NTP/manual UTC; CRC-protected calibration; AT24C32 dual-bank session/history with interval-doubling compaction and RAM fallback |
| Dashboard | Responsive offline assets, live status, mass/temperature history, recipe and calibration forms, CSV export, per-boot token-protected POST controls |
| Connectivity | Wi-Fi station reconnect plus randomly passworded fallback AP; no committed credentials |
| Tooling | Full/lite Arduino exports, reproducible lightweight demo, automated core/protocol/export checks, eight actual firmware build profiles in CI |

**Not included:** direct bean-moisture sensing, a validated coffee recipe, fan-speed or heater-current
measurement, cloud/MQTT, OTA, TLS on the ESP HTTP server, automatic mains-power isolation,
or field/electrical/food-process certification. SHT/DHT redundancy is not an independent safety limiter.

## Firmware: choose the exact board and profile

```sh
python3 -m venv .venv
# Linux/macOS; Windows: .venv\Scripts\activate
. .venv/bin/activate
python -m pip install -r requirements-dev.txt

pio run -e esp8266-full
pio run -e esp32s3-full
```

`pio run` builds both full environments by default. **Build is not upload.** After checking
the exact board and disconnecting load power, upload only the matching environment:

```sh
pio run -e esp8266-full -t upload
# OR: pio run -e esp32s3-full -t upload
pio device monitor -b 115200
```

The simulated firmware starts with a synthetic calibrated 1,000 g load; allow roughly six
seconds for fresh instruments and stability. It waits for an explicit start. Read the boot
console for the **private AP name/password and per-boot control token**. Join that AP and open
the printed address. Tokens and AP passwords change after reboot. Optional station credentials
go in the ignored header described in [configuration](docs/configuration.md), never in Git.

### Hardware commissioning is a separate step

1. Read [pin map](docs/PIN-MAP.md), [hardware](docs/hardware.md) and
   [commissioning checklist](production/commissioning.md). **Full and lite wiring differ.**
2. With actuator power disconnected, copy
   [full_config.example.h](production/full_config.example.h) to
   `src/agridry/full/local_full_config.h`; review every GPIO and PCF address first.
3. Leave both `AGRIDRY_FULL_OUTPUTS` and `AGRIDRY_FULL_HEATER` at **0**. Confirm actual
   sensing, display/keypad, door/airflow inputs, clock and storage before any driver test.
4. Tare the **empty** cabinet, calibrate with a known mass, then load a batch. Nothing in
   a browser can change the compile-time physical-output permissions.

**ESP32-S3 is recommended for new hardware** because it has more GPIO headroom. The NodeMCU
full map deliberately uses boot-strapping GPIO0/2/15 and RX/GPIO3; it requires explicit review
and acknowledgment, and has TX-only serial while the outdoor DHT occupies RX. The carrier's external USB-UART TX
must also be physically isolated/tri-stated for DHT use; TX-only firmware alone is insufficient. Do not reuse
the simpler DHT22 starter wiring for this build.

### Lightweight profile retained

`pio run -e esp8266` / `pio run -e esp32s3` build the original two-DHT22, serial-only
hysteresis controller. Its `idle/running/fault` protocol, configuration and deterministic
JSONL/CSV tools remain supported, but it has **no** weighing, Wi-Fi, TFT or batch-target model.
See [lite profile](docs/lite-profile.md). Arduino IDE users can
[export either profile](arduino-ide/README.md).

## Documentation

| Start here | Engineering reference |
| --- | --- |
| [Operator manual](docs/manual/README.md) | [Architecture & safety states](docs/architecture.md) |
| [Quick start](docs/manual/quick-start.md) | [Parameters & timing](docs/PARAMETERS.md) |
| [Calibration](docs/manual/calibration.md) | [GPIO pin map](docs/PIN-MAP.md) · [S3 PCF2 details](docs/PINS-S3-PCF2.md) |
| [Session operation](docs/manual/operation.md) | [S3 logic netlist](docs/WIRING-S3-PCF.txt) · [Pin configuration](docs/PIN-CONFIG.txt) |
| [Troubleshooting](docs/manual/troubleshooting.md) | [API, serial & CSV](docs/serial-protocol.md) · [Storage format](docs/storage.md) |
| [Feature specification](docs/SPEC-USER-DOCUMENTATION.md) | [Testing & limits](docs/testing.md) · [Hardware/BOM notes](docs/datasheet.md) |
| [Offline documentation index](docs/index.html) | [System](docs/design-system.svg) · [Code](docs/design-code.svg) · [Workflow](docs/design-workflow.svg) · [Logic wiring](docs/wiring-diagram.svg) |

## Repository map

```text
src/agridry/full/   Portable session/scale/journal + Arduino hardware/network adapters
src/agridry/        Shared lightweight controller and profile selection
web/               Maintained HTML/CSS/JS; bundled into flash by tools/embed_dashboard.py
docs/              Manual, parameters, pin maps, diagrams and protocol references
production/        Disarmed configuration templates and commissioning gates
arduino-ide/       Export instructions; generated sketches are ignored
demo/              Full-core virtual bridge + reproducible lightweight telemetry
scripts/           Dashboard server, offline checks and native build helpers
tools/             Dashboard bundler, Arduino exporter, lightweight JSONL/CSV utilities
tests/             C++ core tests, Python integrations/guards, optional browser tests
variants/esp32-s3/ Board-specific notes
compliance/        Open risk register and dependency/license review
media/             Labeled dashboard screenshot and conceptual illustration
future/            Research and deployment work not claimed as implemented
.github/           Firmware/offline/browser CI and review templates
```

After editing the dashboard, run `python3 tools/embed_dashboard.py`. Check it and all native
regressions with `python3 scripts/check.py`. Browser tests are optional; see
[testing](docs/testing.md). CI compiles **both boards × full/lite × simulation/disarmed hardware**;
it never flashes hardware. Passing software tests do not establish hardware safety.

## Reference, rights and responsible use

The supplied [smart-dehumidifier reference](https://github.com/PAVAN-NIKHIL-993/SIH_2026_022/tree/5af194799d7dc97796b2da928e5fc46a8cdcb6bf/smart-dehumidifier)
informed organization and feature coverage. Its incense-drying recipes, power ratings and
pin assumptions are **not** coffee-process guidance. Attribution and the reference MIT notice
are retained in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). No credentials from the
user-provided sketch are included; rotate any credentials previously shared publicly.

The owner has not chosen an open-source license; [LICENSE](LICENSE) reserves rights.
Third-party dependencies retain their licenses. See [compliance](compliance/README.md),
[security boundaries](SECURITY.md), [contributing](CONTRIBUTING.md) and [changelog](CHANGELOG.md).
