# Compliance, rights and limitations

**Experimental prototype. No regulatory, electrical, crop-quality or food-safety certification.**
This directory is a review aid, not legal advice, a certificate or a completed safety case.

## Project and reference rights

The owner has not chosen an open-source license. [LICENSE](../LICENSE) reserves rights;
do not assume a permissive license or contribution terms. Reference-derived attribution and
the supplied smart-dehumidifier project's MIT notice are retained in
[THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md). Its different incense process/power claims
are not AgriDry coffee-processing or production guidance.

## Dependency inventory

Libraries/toolchains are downloaded by the build system, **not vendored**. Inspect actual
resolved packages and retain all required notices before distributing firmware/binaries.
This table is an initial inventory, not an exhaustive SBOM or redistribution analysis.

| Dependency | Pinned baseline | Upstream license / notice |
| --- | --- | --- |
| ESP8266 Arduino via platform 4.2.1 | Core 3.1.2 | Mixed component licenses; [core notices](https://github.com/esp8266/Arduino) |
| ESP32 Arduino via platform 6.9.0 | Core 2.0.17 | LGPL-2.1 core plus other components; [upstream](https://github.com/espressif/arduino-esp32) |
| DHT sensor library | 1.4.7 | MIT; [license](https://github.com/adafruit/DHT-sensor-library/blob/1.4.7/license.txt) |
| Adafruit Unified Sensor | 1.1.15 | Apache-2.0; [license](https://github.com/adafruit/Adafruit_Sensor/blob/1.1.15/LICENSE.txt) |
| Adafruit SHT31 | 2.2.2 | BSD-3-Clause text; [license](https://github.com/adafruit/Adafruit_SHT31/blob/2.2.2/license.txt) |
| HX711 (bogde) | 0.7.5 | MIT; [license](https://github.com/bogde/HX711/blob/0.7.5/LICENSE) |
| RTClib | 2.1.4 | MIT; [license](https://github.com/adafruit/RTClib/blob/2.1.4/license.txt) |
| Adafruit GFX | 2.0.0 | BSD-2-Clause text; [license](https://github.com/adafruit/Adafruit-GFX-Library/blob/2.0.0/license.txt) |
| Adafruit ILI9341 | 1.7.1 | BSD-style source notice; retain/review [header notice](https://github.com/adafruit/Adafruit_ILI9341/blob/1.7.1/Adafruit_ILI9341.h) and all upstream text |
| Adafruit BusIO | 1.17.4 | MIT; [license](https://github.com/adafruit/Adafruit_BusIO/blob/1.17.4/LICENSE) |
| PlatformIO Core (development) | 6.1.19 | Apache-2.0; [upstream](https://github.com/platformio/platformio-core) |
| playwright-core (optional tests) | 1.65.2 | Apache-2.0; [upstream](https://github.com/microsoft/playwright) |
| @sparticuz/chromium (optional tests) | 158.0.0 | MIT wrapper; Chromium/bundled components have additional notices; [upstream](https://github.com/Sparticuz/chromium) |

Optional browser dependencies and transitive modern-tar are locked under tests/browser and
are **not dashboard runtime dependencies or firmware assets**. No remote font, analytics,
product imagery or third-party JavaScript framework is bundled in the local UI. Actual
license obligations still require review; a package license label alone is not sufficient.

## Installation/process review

Identify actual deployment country, supply, radio module, enclosure, battery, food-contact
materials and intended users before assessing applicable requirements with qualified reviewers.
No BIS, CE, FCC or other approval is asserted. Use independent thermal/power/door protection,
calibrated instruments, uncertainty records and a validated product-moisture/storage method.

Neither air RH, a mass-balance target, ETA, Finished, a timeout nor a green CI run proves safe
storage, microbial reduction or product quality. See [open risks](risk-register.md),
[security](../SECURITY.md) and [commissioning](../production/commissioning.md). All physical
validation gates remain open without installation-specific evidence.
