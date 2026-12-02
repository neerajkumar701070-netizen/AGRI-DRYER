# Arduino IDE workflow

The maintained firmware lives in [src/agridry](../src/agridry). Export a sketch so Arduino IDE
and PlatformIO use the **same** controller; do not maintain a separate copy of the algorithm.

## Export

From the repository root, with Python 3.9+:

```sh
python3 tools/export_arduino.py
```

Open `arduino-ide/export/AGRI_DRYER/AGRI_DRYER.ino` in Arduino IDE 2.x. The generated folder is
ignored by Git. The exporter refuses to replace an existing folder: preserve any local edits
and use a new output folder, for example:

```sh
python3 tools/export_arduino.py --output arduino-ide/export/AGRI_DRYER_REVIEW
```

Arduino sketch folder names must be valid identifiers (letters/underscores first; then letters,
numbers, underscores; at most 63 characters). No third-party source is vendored in the export.
Per-device `local_config.h` is deliberately **not copied**, so an export starts simulated and
disarmed even if the working checkout has hardware settings.

## Board and library setup

Install the board package appropriate to your physical board in Boards Manager:

| Target | Package / selection matching the PlatformIO baseline |
| --- | --- |
| ESP8266 NodeMCU | ESP8266 Community core **3.1.2**, NodeMCU 1.0 (ESP-12E Module) |
| ESP32-S3 | Espressif `esp32` core **2.0.17**, ESP32S3 Dev Module; verify flash/PSRAM settings |

For native USB on ESP32-S3, enable USB CDC on boot and select the appropriate USB mode/port.
Different S3 carriers may use a UART bridge instead. Do not guess memory sizes from the word
“S3”; see [variant notes](../variants/esp32-s3/README.md).

For **physical sensors**, install these via Library Manager:

- Adafruit **DHT sensor library 1.4.7**.
- Adafruit **Adafruit Unified Sensor 1.1.15**.

The default simulation path does not include the DHT driver. Compile and upload only to the
matching board with actuator power disconnected. Open Serial Monitor at 115200 baud and select
a newline terminator. Wait at least 2.5 seconds for the first sample before sending `start`.

## Real-sensor configuration

Read [hardware](../docs/hardware.md) and [configuration](../docs/configuration.md) first. Copy
[the disarmed example](../production/local_config.example.h) into the exported sketch as
`src/agridry/local_config.h`. Verify all pin numbers. Keep both actuator enable switches at
zero while testing sensors. Arduino IDE may not show nested files as tabs; use an external
editor for that header. Recompile and re-upload after every change.

The exporter is covered by offline tests, but the checked-in CI firmware builds use
**PlatformIO**, not Arduino IDE. An exported sketch still requires an actual IDE compilation
and board/USB verification. Make durable source changes in the repository, then export into
a new folder; generated sketch edits are not synchronized back automatically.
