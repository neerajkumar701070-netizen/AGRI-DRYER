# Configuration and safe defaults

## Profiles are separate contracts

| Environment | Source profile | Sensing / interface |
| --- | --- | --- |
| `esp8266-full` | Full, NodeMCU | Weighing + batch workflow + offline dashboard + TFT/keypad adapters |
| `esp32s3-full` | Full, ESP32-S3 | Same full features, separate GPIO map |
| `esp8266` | Lite, NodeMCU | Two DHT22s / serial-only hysteresis controller |
| `esp32s3` | Lite, ESP32-S3 | Same lightweight features, separate GPIO examples |

All clean profiles start **simulated and disarmed**. `pio run` defaults to both **full**
environments. Do not confuse the [full pin map](PIN-MAP.md) with [lite wiring](lite-profile.md).

## Full configuration

The maintained defaults are in `src/agridry/full/config.h`. With load power disconnected,
review and copy [full_config.example.h](../production/full_config.example.h) to
`src/agridry/full/local_full_config.h`. Do not overwrite an existing reviewed local header.

| Switch | Default | Meaning |
| --- | --- | --- |
| `AGRIDRY_FULL_HARDWARE` | 0 | 0: synthetic sensors, RAM history; 1: physical instruments/PCFs/TFT/RTC/EEPROM |
| `AGRIDRY_FULL_OUTPUTS` | 0 | Physical exhaust/heater-enable commands permitted only with hardware mode |
| `AGRIDRY_FULL_HEATER` | 0 | Separate heater opt-in; requires outputs, door/I/O and airflow proof |
| `AGRIDRY_FULL_NETWORK` | 1 | Local HTTP/AP/station service; set 0 for keypad/TFT-only operation |
| `AGRIDRY_ACK_BOOTSTRAP_PINS` | 0 | NodeMCU hardware mode requires explicit acknowledgment of GPIO0/2/15 and RX use |

NodeMCU RX/GPIO3 use additionally needs reviewed **hardware isolation of USB-UART TX** during
DHT operation. TX-only firmware cannot isolate an external bridge. This is not a drop-in
harness for an unmodified carrier; see [pin-map warnings](PIN-MAP.md).

Physical mode configures heater PWM **safe-low even when disarmed**. TFT, keypad, sensors,
clock, storage and buzzer may operate with outputs disabled; the switches are not a power
isolation mechanism. Board-reset and PCF power-up levels require independent hardware design.

PCF addresses can be overridden with `AGRIDRY_PCF_KEYPAD_ADDRESS` (default `0x20`) and
`AGRIDRY_PCF_IO_ADDRESS` (`0x21`); EEPROM `AGRIDRY_EEPROM_ADDRESS` defaults to `0x57`.
They must be valid and distinct. Verify actual straps with an I²C scan before attaching loads.
The fixed board maps deliberately avoid arbitrary GPIO overrides; change maintained code
only after a schematic review and regression testing. See [PIN-CONFIG.txt](PIN-CONFIG.txt).

Compile guards reject non-boolean switches, simulated sensors plus outputs, heater without
output permission, unsupported ESP targets and invalid/conflicting PCF addresses. They cannot
verify actual wiring, power ratings, a stuck airflow switch or independent protection.

## Wi-Fi secrets and local control

Optionally copy [network_secrets.example.h](../production/network_secrets.example.h) to
`src/agridry/full/network_secrets.h`, then enter your station credentials **locally**. Both
live headers are ignored by Git and excluded from Arduino exports. Never paste real tokens,
passwords or `.env` files into an issue/PR. Previously shared credentials should be rotated.

With no SSID, the device starts a private AP immediately. With an SSID, it retries station
connection every 30 seconds and starts a fallback AP after 30 seconds without connection.
The fallback AP remains available after station recovery; it is not automatically disabled.
The console prints a randomized AP name, 16-hex-character AP password and 32-hex-character
**per-boot control token**. The token is not exposed by a device API or embedded in HTML.

HTTP is unencrypted and status/history/CSV are readable without the token. Mutations require
POST, a token header and form data; supplied Origin must match the device host. Keep the
device on a trusted isolated local network. No internet-facing reverse proxy, cloud login,
TLS, OTA, MQTT or persistent browser token storage is provided. Disabling networking avoids
HTTP exposure, but does not add physical safety or authenticate local keypad/serial access.

## Recipes, calibration and time

- Set IM/FM/setpoint through the setup UI, keypad or shared commands. Recipe is locked when
  the batch starts; live air setpoint remains adjustable within validated numeric bounds.
- These are **example numeric bounds**, not a validated coffee recipe. See
  [PARAMETERS.md](PARAMETERS.md) and the [operator manual](manual/README.md).
- Tare/calibration are setup-only. A CRC-protected record is stored in internal emulated
  EEPROM/flash; session/history live on the external AT24C32. Flash writes can wear/fail.
- DS3231 must have a valid time and suitable battery circuit. Optional NTP uses station
  connectivity; a token-protected manual UTC update is also available. Unknown UTC is null,
  never a fabricated date. No timezone changes the mass model or safety timers.

## Arduino IDE and test isolation

[Arduino export](../arduino-ide/README.md) defaults to full; use `--profile lite` explicitly
for the small controller. Exports reset the selection, omit live private headers and start
simulated/disarmed. Configure the **exported** live header separately; generated changes do
not synchronize back into maintained sources.

Host tests define `AGRIDRY_IGNORE_LOCAL_CONFIG=1`. That is test isolation, **not** an actuator
interlock. Real firmware uses local headers if present. Record the exact commit, board,
profile and reviewed configuration for every bench run; no repository default approves
energizing a heater.
