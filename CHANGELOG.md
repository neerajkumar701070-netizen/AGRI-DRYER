# Changelog

## 0.1.0 — 2026-12-02

### Added

- Reference-layout folders for Arduino IDE, compliance, demos, documentation, future work,
  media, production preparation, scripts, firmware, tools, and ESP32-S3 notes.
- Shared, portable control core and ESP8266/ESP32-S3 Arduino adapters.
- Simulated sensors by default; explicit configuration for two physical DHT22 sensors.
- Hysteretic ventilation, optional disarmed auxiliary heat, latched faults, and compile-time
  output/pin interlocks.
- Serial command interface and fixed-buffer JSONL telemetry without networking credentials.
- Reproducible desktop demo, telemetry validation/CSV tools, and Arduino sketch export.
- Offline unit/integration checks and a GitHub Actions firmware-build matrix.
- Hardware, commissioning, risk, configuration, testing, and protocol documentation.

### Clarified

- The earlier README described a research vision. Moisture measurement, automatic completion,
  cloud monitoring, and production validation remain future work.
- The repository remains AGRI-DRYER. Source code is newly authored for this starter; it is not
  recovered from the reference screenshot.
- No open-source license is presumed on the owner's behalf.
