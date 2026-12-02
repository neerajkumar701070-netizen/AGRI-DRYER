# AgriDry full-profile implementation specification

Version 0.2.0 · ESP8266 NodeMCU / ESP32-S3 · experimental research firmware.

## Functional contract

| Requirement | Implemented behavior | Boundary / evidence needed |
| --- | --- | --- |
| Calibration and batch mass | Signed HX711 slope, empty tare, known-mass calibration, filtered stable load, locked W0 | Actual load-cell accuracy/mechanics/temperature drift need bench evidence |
| Moisture triangle | Constant-solids dry matter, target mass, estimated wet-basis moisture and progress | Wrong IM/spilled material invalidate it; no direct moisture measurement |
| Forecast | Rolling OLS on stable mass/active time, warm-up heuristic labeled, plateau forecast withheld | No crop-physics validation or predictive food-safety result |
| Session lifecycle | Start, operator/door pause, explicit resume, continuous 60 s target confirmation, lower-target continue, finish/new batch | Target and finish are not storage-safety approval |
| Regulation | PI heater request, humidity/thermal/scheduled exhaust, external fan 2 | Commanded signals only; real airflow and thermal performance unvalidated |
| Faults | Freshness, sensor/scale/I/O, overload/load plausibility, hot primary/backup, airflow, no-rise and 24 h limit | Independent thermal/door/emergency isolation required; no hard-real-time or single-fault guarantee |
| Local controls | TFT text/status, 4×4 keypad, serial where RX available, shared actions | NodeMCU physical RX is occupied; TFT is not the browser graph |
| Time and retention | RTC/NTP/manual UTC, CRC calibration, dual-bank AT24C32 session/history, compaction and RAM fallback | Bounded history, no immutable multi-batch archive or real EEPROM wear/power-fail certification |
| Offline dashboard | Local assets, live status/history/canvas charts/CSV, recipe/calibration/time, token-gated mutations, disconnected UI gating | Device HTTP unencrypted; trusted LAN only; read-only data is public to LAN clients |
| Network recovery | Station reconnect, randomly passworded fallback AP, boot token | AP remains after station recovery; no TLS, cloud, MQTT or OTA |
| Tooling and tests | Native core/unit/API/export/guards, browser checks, eight actual firmware compile profiles in CI | Compilation and synthetic tests are not flashing or physical commissioning |

## Operator requirements

Read the [manual](manual/README.md); verify independent initial/product-moisture measurements,
correct profile/wiring, current calibration, load, door/airflow and protections. Export CSV
before new batch. Treat RAM-only storage and unavailable UTC honestly. Fault resets never
resume heating; restored interrupted sessions are paused until inspected and deliberately resumed.

## Safety assumptions

The design assumes continuous MCU service, truthful reasonably fresh sensors, correct
low-voltage wiring, a functioning proof switch and engineered drivers. Synchronous libraries
can block; software checking on return cannot cut power during a hang. PCF power-up levels,
brownouts, welded drivers, passive solar heat, battery faults and a failed MCU require
independent protection. Never use browser/serial commands as an E-stop.

Example 55% IM, 11% FM, 40 °C setpoint /55 °C software high limit are numeric examples,
not coffee-process recommendations. No certifications, crop-quality improvements, installed
hardware or field trials are represented by screenshots or test output.

## Source and maintenance

[Architecture](architecture.md) maps each feature to maintained modules. Edit `web/`, then
regenerate the flash dashboard. `tools/export_arduino.py` selects full/lite without copying
private headers. [Testing](testing.md) distinguishes host doubles, C++ simulations, browser
checks and actual ESP cross-compilation. Follow [contribution guidelines](../CONTRIBUTING.md)
and retain reference/dependency notices. [LICENSE](../LICENSE) remains rights-reserved until
the owner chooses otherwise.
