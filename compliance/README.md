# Compliance, rights, and limitations

**Status: experimental prototype. No certification or production-readiness claim.**

This directory records boundaries and questions to review; it is not a certificate, legal
opinion, electrical approval, food-safety plan, or evidence of compliance.

## Rights and third-party software

The owner has not selected an open-source license. [LICENSE](../LICENSE) reserves rights
rather than assigning a permissive license without approval. Review an explicit license
choice before external redistribution or accepting contributions under assumed terms.

Dependencies are fetched by the build system, not copied into this repository:

| Dependency | Pinned baseline | Upstream license / notice source |
| --- | --- | --- |
| ESP8266 Arduino core (via espressif8266 platform 4.2.1) | Core 3.1.2 | Mixed upstream component licenses; review [upstream notices](https://github.com/esp8266/Arduino) |
| ESP32 Arduino core (via espressif32 platform 6.9.0) | Core 2.0.17 | LGPL-2.1 core plus other components; review [upstream notices](https://github.com/espressif/arduino-esp32) |
| Adafruit DHT sensor library | 1.4.7 | MIT; [upstream license](https://github.com/adafruit/DHT-sensor-library/blob/master/license.txt) |
| Adafruit Unified Sensor | 1.1.15 | Apache-2.0; [upstream license](https://github.com/adafruit/Adafruit_Sensor/blob/master/LICENSE.txt) |
| PlatformIO Core (development tool) | 6.1.19 | Apache-2.0; [upstream license](https://github.com/platformio/platformio-core/blob/develop/LICENSE) |

This table is a starting inventory, **not** an exhaustive software bill of materials or
redistribution analysis. Verify the exact resolved packages and all transitive components,
retain required notices, and review obligations before shipping binaries or products. Build
tools do not transfer their licenses onto your independently authored project automatically.

## Engineering and food-processing review

- Identify the actual deployment country, electrical supply, radio module, enclosure, battery,
  food-contact materials, environmental rating, and intended users before assessing rules.
- Determine applicable electrical, battery, radio/EMC, mechanical, and food-processing
  requirements with qualified reviewers. No CE, BIS, FCC, or other approval is asserted.
- Use independent thermal protection and qualified power-system design; a software high
  limit is not a certified safety function.
- Validate sensor calibration, representative placement, airflow, cleaning, contamination,
  crop temperature limits, product-moisture measurement, and storage outcomes.
- Record uncertainty, failure modes, and test evidence. Do not infer safe storage or pathogen
  control from a temperature/RH trace or from reaching a demonstration time limit.

See the [risk register](risk-register.md) and
[production checklist](../production/commissioning.md). All production checks remain open
until supported by evidence for a specific hardware revision and installation.
