# Arduino IDE workflow

Export the maintained sources rather than keeping an independent `.ino` control algorithm.
**Full is the default**; the smaller v0.1 controller remains available explicitly.

```sh
python3 tools/export_arduino.py
# Or the serial-only DHT22 profile, in a different new folder:
python3 tools/export_arduino.py --profile lite --output arduino-ide/export/AGRI_DRYER_LITE
```

Open `arduino-ide/export/AGRI_DRYER/AGRI_DRYER.ino` in Arduino IDE 2.x. Export refuses to
replace an existing path; preserve local edits and choose a fresh output folder. Sketch
folder names must be valid identifiers of at most 63 characters. Generated sketches are
ignored by Git and do not synchronize back into maintained sources.

`build_profile.h` in the export selects the profile for **all** nested Arduino compilation
units. `src/main.cpp` is not exported, so there is a single setup/loop wrapper. Private
`local_config.h`, `local_full_config.h`, `network_secrets.h` and `secrets.h` are omitted.
Exports therefore start **synthetic and disarmed**, even if the source checkout is configured
for hardware. LICENSE/reference notices are retained; dependencies are not vendored.

## Board cores

| Target | Matching PlatformIO baseline / IDE selection |
| --- | --- |
| NodeMCU ESP8266 | ESP8266 Community core **3.1.2**, NodeMCU 1.0 (ESP-12E Module) |
| ESP32-S3 | Espressif `esp32` core **2.0.17**, ESP32S3 Dev Module; verify exact flash/PSRAM/USB |

Use the correct board/core, not the generic Arduino Uno target. Newer Espressif 3.x cores
change LEDC APIs and are **not** the pinned baseline. For S3 native USB, enable USB CDC on
boot and the matching hardware USB mode. Review [S3 notes](../variants/esp32-s3/README.md).

## Full hardware libraries

Install matching versions via Library Manager for physical full mode:

| Library | Baseline |
| --- | --- |
| DHT sensor library (Adafruit) | 1.4.7 |
| Adafruit Unified Sensor | 1.1.15 |
| Adafruit SHT31 Library | 2.2.2 |
| HX711 (bogde) | 0.7.5 |
| RTClib (Adafruit) | 2.1.4 |
| Adafruit GFX Library | 2.0.0 |
| Adafruit ILI9341 | 1.7.1 |
| Adafruit BusIO | 1.17.4 |

Wi-Fi/HTTP, Wire and EEPROM come from the selected ESP board core. The default full
simulation does not include physical sensor/TFT libraries; its Wi-Fi dashboard uses core
libraries. Lite physical builds need only DHT/Unified Sensor.

## Configuration and upload

Read [configuration](../docs/configuration.md), [full GPIO map](../docs/PIN-MAP.md) and
[commissioning](../production/commissioning.md) first. With actuator power isolated, copy
`production/full_config.example.h` into the **exported** `src/agridry/full/local_full_config.h`
and review every pin/address. Keep both physical-output permissions zero. Optional station
credentials go in exported `src/agridry/full/network_secrets.h`, never in public code.

NodeMCU's external USB-UART TX must be isolated/tri-stated in hardware during outdoor DHT
use; TX-only firmware cannot accomplish that. An unmodified carrier may not be suitable.
NodeMCU full mode uses bootstrap pins and RX for DHT data; disconnect the outdoor DHT data
line during upload and use TX-only console plus keypad/web afterward. Do not transfer lite
pin maps or config macros to full builds. Recompile/reupload after configuration changes.

CI builds the maintained source with **PlatformIO**, not the Arduino GUI. Export structure,
profile guards and private-file exclusion have automated checks, but an actual Arduino IDE
compile/upload/USB verification remains a separate commissioning task. A successful export
is not evidence of a successful IDE build or safe physical operation.
