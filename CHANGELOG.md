# Changelog

## 0.2.0 — 2026-12-02

### Added

- Separate full-feature ESP8266 NodeMCU / ESP32-S3 firmware environments, with safe simulated
  defaults and independently gated physical fan/heater permissions; lite environments retained.
- Portable batch state machine: locked initial mass, initial/final moisture recipe, continuous
  stable target confirmation, pause/resume, lower-target continue, finish/new batch and alarms.
- HX711 filtered weighing, stable/overload/disconnect checks, empty tare, signed reference
  calibration and CRC-protected internal calibration storage.
- Explicit constant-solids moisture estimates/progress and fixed-memory rolling-regression ETA,
  labeled warm-up assumption and no meaningful-loss forecast suppression.
- SHT30/SHT31 + inside DHT11 fallback, outside DHT11, door/I/O/airflow checks, PI/PWM heater,
  thermal/humidity/scheduled exhaust and no-rise/over-temperature/run-time fault handling.
- ILI9341 write-only software-SPI status display, PCF8574 keypad/I/O and shared action dispatch.
- DS3231/NTP/manual UTC and transactional AT24C32 dual-bank history/session recovery with
  CRC/readback, interval-doubling compaction, corruption reporting and visible RAM fallback.
- Self-contained responsive local dashboard with charts/CSV, recipe/calibration/time controls,
  per-boot control tokens, randomized private AP credentials and station reconnect/fallback.
- Full-core synthetic HTTP/browser demonstration, expanded core/protocol/export/guard tests,
  optional browser checks and eight actual firmware cross-build configurations in CI.
- Full/lite Arduino export selection, private-header exclusion, deterministic dashboard bundler,
  manual, parameter/pin references, diagrams, security/contribution guidance and notices.

### Changed / clarified

- Default PlatformIO and Arduino-export profiles are full; original `esp8266`/`esp32s3` names
  continue to mean lite. Wiring, config macros and protocols are explicitly separated.
- ESP8266 physical full mode requires reviewed bootstrap-pin acknowledgment and uses RX for
  outdoor DHT, so its console is TX-only. ESP32-S3 is recommended for new hardware.
- The supplied pinned smart-dehumidifier reference informed organization/feature coverage;
  attribution and its MIT notice are retained. Its incense recipe/power claims are not reused
  as coffee guidance. No pasted live credentials are included.
- Moisture/target/ETA are estimates, Finished is an operator action, and software tests or a
  green firmware compile do not establish physical safety, actual crop moisture or production
  readiness. No physical commissioning or field results are claimed.

## 0.1.0 — 2026-12-02

### Added

- Requested professional folder layout and original shared ESP8266/ESP32-S3 starter.
- Two-DHT22 / synthetic adapters, hysteretic ventilation, optional disarmed heat, serial
  commands, bounded JSONL telemetry and fault/compile-time output/pin interlocks.
- Deterministic eleven-record desktop fixture, telemetry validation/CSV tools, Arduino export,
  host-double/controller/tool tests and actual firmware-build CI.
- Initial hardware, risk, commissioning, project-vision and licensing-boundary documentation.

No open-source license was presumed on the owner's behalf; project rights remain reserved.
