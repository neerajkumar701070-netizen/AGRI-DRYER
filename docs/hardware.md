# Hardware guide — prototype only

> This is a low-voltage integration guide, **not a mains-wiring schematic**. Do not connect
> a powered motor or heater while experimenting with firmware. Obtain qualified electrical
> design/review for the actual power system and local requirements.

## Supported starter hardware

| Component | Starter support |
| --- | --- |
| ESP8266 NodeMCU v2 | PlatformIO environment `esp8266`, board ID `nodemcuv2` |
| ESP32-S3 DevKitC-1 | Environment `esp32s3`, generic `esp32-s3-devkitc-1`; verify actual flash/PSRAM/module |
| Two DHT22 sensors | Chamber and ambient air temperature/RH; one data GPIO each |
| Solar collector and drying chamber | External mechanical/thermal system; not controlled directly |
| Ventilation fan and suitable driver | Optional logical on/off request, disabled by default |
| Auxiliary heater and independent protections | Optional, separately disabled; not required for solar drying |

DHT11 support was an early idea in the original README; this implementation explicitly uses
**DHT22**, not auto-detection. Neither is a bean-moisture probe. Do not substitute a DHT11
without changing the driver and validating its suitability.

## Example GPIO assignments

These are the examples in [local_config.example.h](../production/local_config.example.h),
**not a statement about hardware already present in your dryer**. Numbers are SoC GPIOs,
not connector positions or board-label numbers.

| Signal | ESP8266 NodeMCU | ESP32-S3 example |
| --- | --- | --- |
| Chamber DHT22 data | GPIO4 / D2 | GPIO4 |
| Ambient DHT22 data | GPIO12 / D6 | GPIO5 |
| Fan driver input | GPIO5 / D1 | GPIO6 |
| Optional heater driver input | GPIO14 / D5 | GPIO7 |

Use 3.3 V-compatible logic. Power the sensors appropriately for a 3.3 V data interface,
share low-voltage signal ground as the circuit design requires, and use suitable data pull-ups
(typically 4.7–10 kΩ to 3.3 V; some breakout boards include them). Never pull an ESP input to
5 V. Verify the actual sensor pinout; bare sensors and breakout modules differ. Keep wiring
short and away from motor switching noise.

Mount the chamber sensor where it measures representative air, not a heater surface or wet
product. Place the ambient sensor outside the chamber, shielded from direct solar heating and
rain. Avoid condensation, saturation, contaminated air, and temperatures beyond the sensor's
rated range. Verify against a reference instrument before making process decisions.

The conservative firmware pin allowlists avoid several common boot/flash/USB conflicts, but
**cannot know every carrier board's routing**. Review your board schematic. ESP32-S3 native
USB commonly uses GPIO19/20; flash/PSRAM and strapping pins must not be repurposed blindly.
See [ESP32-S3 notes](../variants/esp32-s3/README.md).

## Actuator and power boundaries

- A GPIO is a logic signal only. Never power a fan, relay coil, or heater from a GPIO.
- Use a properly rated, 3.3 V-compatible driver and appropriate suppression for inductive
  loads. Verify polarity and default-off behavior without load power.
- An active-low relay may energize during boot even if firmware later commands off. Provide
  hardware biasing/interlocks; do not depend only on the software initialization sequence.
- An auxiliary heater needs an **independent** temperature limiter/thermal fuse, appropriate
  power isolation, physical disconnect, fusing, enclosure, and qualified design review.
- A fan-on fault response requires an independently powered, working fan. Blockage, driver
  failure, or loss of solar/battery power defeats that response. Passive thermal protection
  must not depend on the MCU or serial connection.
- Solar panels and batteries require a suitable charge controller, protection, wiring,
  and enclosure; no battery-management or charging code is provided.
- USB flashing/testing and the actuator power domain must be safely isolated according to
  the actual design. Do not prototype mains connections on a breadboard.

Start with [real sensors and all outputs disabled](configuration.md), then follow the
[commissioning checklist](../production/commissioning.md). No unattended operation or
food-safety assurance is implied by a successful compile or passing unit tests.
