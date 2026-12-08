# Lightweight profile (original v0.1 controller)

The retained `esp8266` and `esp32s3` environments are a small **two-DHT22, serial-only**
controller. This page does not describe the default full profile. Do not mix these maps,
commands or configuration with [full](architecture.md).

## Build, hardware and configuration

```sh
pio run -e esp8266
pio run -e esp32s3
python3 tools/export_arduino.py --profile lite --output arduino-ide/export/AGRI_DRYER_LITE
```

Defaults in `src/agridry/config.h`: simulated sensors, no configured GPIO writes, outputs=0,
heater=0. To read physical DHT22s with load power disconnected, review and copy
[local_config.example.h](../production/local_config.example.h) to ignored
`src/agridry/local_config.h`. Both actuator permissions stay zero. Install DHT 1.4.7 and
Unified Sensor 1.1.15 for Arduino hardware builds; PlatformIO resolves them automatically.

| Signal | Lite NodeMCU example | Lite S3 example |
| --- | --- | --- |
| Chamber DHT22 data | GPIO4 / D2 | GPIO4 |
| Outside DHT22 data | GPIO12 / D6 | GPIO5 |
| Fan logic | GPIO5 / D1 | GPIO6 |
| Optional heater logic | GPIO13 / D7 | GPIO7 |

These are not connector positions or universal carrier pinouts. Use 3.3 V-safe signals,
proper DHT pull-ups and engineered drivers; never connect loads to GPIO. Lite pin allowlist
is NodeMCU 4/5/12/13/14, S3 4–18; configured sensor/output pins must be distinct. Output and
heater polarity macros default active-high and can be reviewed for a particular driver.
Hardware bias/protection is required before firmware executes. Review
[commissioning](../production/commissioning.md) even for the smaller implementation.

| Setting | Lite default |
| --- | --- |
| Target / software high limit | 40 /55 °C, engineering examples only |
| Thermal fan hysteresis | ON at 42, OFF at/below 38 °C |
| Humidity ventilation | ON at RH≥70% and inside AH advantage≥0.5 g/m³; release at RH≤65% or no advantage |
| Optional heat | Hysteresis, requires explicit output/heater permissions; off while fan requested |
| Sensing / freshness | 2.5 s samples /10 s maximum age |
| Maximum run | Six hours → fault, never successful completion |
| Telemetry | Every 5 s and after recognized serial commands |

## State machine and serial

`idle` → explicit start → `running`; stop returns to idle unless faulted. Invalid/stale
samples, invalid config, over-temperature and run timeout enter latched `fault`. First fault
is preserved. Reset needs fresh valid/cool readings (≤53 °C) and returns **idle**, never
running. Stale samples are checked before replacement. No completion, scale, RTC/session
persistence, network listener, PCF or TFT exists in this profile.

115200 baud, lower-case ASCII, LF or CRLF:

| Command | Meaning |
| --- | --- |
| `status` | Emit telemetry |
| `start` | Requires fresh valid instruments and idle |
| `stop` | Stop normal operation; cannot bypass fault/cooling |
| `reset` | Safe explicit fault reset to idle |
| `help` | List commands |

At most 31 printable bytes/line, 32 serial bytes serviced/loop; overlong/control-byte lines
are discarded through LF. Start/reset acknowledge acceptance then emit telemetry. Stop
acknowledges receipt even if fault remains: inspect state. ROM boot text is not JSON.

## Lite JSONL and CSV

Telemetry fields (strict schema used by `tools/telemetry.py`):

| Field(s) | Type / meaning |
| --- | --- |
| `type` | `telemetry` |
| `uptime_ms`, `sensor_age_ms` | Unsigned 32-bit ms; age null before sample; uptime wraps, not UTC |
| `sensor_mode` | simulated /hardware |
| `state`, `fault` | idle/running/fault; none/configuration/invalid_sensor/stale_sensor/over_temperature/run_timeout |
| `sensor_ok` | Existing plausible fresh sample; can be true while an earlier fault stays latched |
| `chamber_c`, `ambient_c` | Air °C /null |
| `chamber_rh_pct`, `ambient_rh_pct` | Air RH percent /null |
| `fan_requested`, `heater_requested` | Logical demand booleans |
| `outputs_enabled` | Compile-time permission |
| `fan_output`, `heater_output` | Commanded booleans after permission; **not measured hardware feedback** |

Finite invalid readings can remain as diagnostics with sensor_ok false; unavailable values
are null, never NaN/Infinity. There is no bean-moisture value. Boot/ack/help/error JSON may be
mixed with telemetry; `--mixed` skips other valid JSON objects, not arbitrary text.

```sh
python3 scripts/run_demo.py
python3 tools/validate_telemetry.py demo/sample-telemetry.jsonl
mkdir -p demo/out
python3 tools/telemetry_to_csv.py demo/sample-telemetry.jsonl demo/out/session.csv
```

The reproducible eleven-record demo is synthetic. Validator rejects duplicate/missing/extra
keys, unsafe output combinations, non-finite/type/range errors. CSV refuses overwrites,
uses True/False booleans and empty nulls. These tools are **not** schema-2 full-status tools;
full uses [HTTP history/CSV](serial-protocol.md) instead.
