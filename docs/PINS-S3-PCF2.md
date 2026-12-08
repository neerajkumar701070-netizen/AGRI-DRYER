# ESP32-S3 + second PCF8574 contract

This is the **full** ESP32-S3 map; use environment `esp32s3-full` and verify the actual
DevKitC/module/carrier. The generic 8 MB target does not guarantee PSRAM or a particular
connector layout. [Full GPIO map](PIN-MAP.md) and [S3 logic netlist](WIRING-S3-PCF.txt) are
normative for wiring; no heater/mains power schematic is supplied.

## S3 direct connections

I²C: **SDA GPIO8, SCL GPIO9**. Heater RPWM: **GPIO5**. HX711: DOUT **GPIO16**, SCK **GPIO15**.
Inside/outdoor DHT11: **GPIO4 / GPIO6**. TFT software SPI: MOSI **11**, clock **12**, DC **10**,
CS **13**, RESET **14**, no MISO. Native USB GPIO19/20 are not reused by this map.

## Expanders

| Port | PCF1 `0x20` | PCF2 `0x21` |
| --- | --- | --- |
| P0 | Keypad row 1 | Heater-enable stage, active HIGH |
| P1 | Keypad row 2 | Exhaust-fan enable stage, active HIGH |
| P2 | Keypad row 3 | Buzzer driver, active LOW |
| P3 | Keypad row 4 | Door input, LOW only when closed |
| P4 | Keypad column 1 | Airflow proof, LOW only when asserted |
| P5 | Keypad column 2 | Unused, released HIGH |
| P6 | Keypad column 3 | Unused, released HIGH |
| P7 | Keypad column 4 | Unused, released HIGH |

PCF2 must be a **distinct address**. Set physical A0/A1/A2 straps for the selected module
and scan the bus with load power isolated. PCF8574A address ranges differ; use the config
macros rather than assuming a label establishes the address. SHT30/31 `0x44`, DS3231 `0x68`
and AT24C32 `0x57` share the 3.3 V-safe bus.

P3/P4 are written high to release them as quasi-bidirectional inputs. Closed/proven switches
pull them to ground; open/broken wires must read high and inhibit heat. No software check
can detect a permanently shorted proof input. Use independent hardware interlocks.

PCF8574 source current and power-on HIGH behavior require a reviewed buffer/fail-low gate
for active-high enable stages. Do not attach coils/motors/heaters directly. A physical
BTS7960 enable also needs safe PWM, external inactive bias, and hardware thermal isolation.

Start with the [disarmed config](../production/full_config.example.h). Seeing `hardware`
in the dashboard does **not** mean actuation is enabled or safe. Verify every signal under
boot/reset/upload/brownout conditions before supervised load tests.
