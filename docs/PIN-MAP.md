# Full-profile GPIO and I²C map

**Logic-side reference only — not a power schematic or approval to energize loads.**
Maps correspond to `src/agridry/full/config.h`, not the lite DHT22 starter.
All pin numbers below are **SoC GPIO numbers**, not connector positions. Verify the exact
module/carrier, pull resistors and voltage levels before connecting anything.

## Controller pins

| Signal | ESP8266 NodeMCU | NodeMCU label | ESP32-S3 | Connection / caveat |
| --- | --- | --- | --- | --- |
| I²C SDA | GPIO4 | D2 | GPIO8 | Both PCFs, SHT30/31, DS3231, AT24C32; 3.3 V bus |
| I²C SCL | GPIO5 | D1 | GPIO9 | 100 kHz; review combined module pull-ups |
| Heater RPWM | GPIO12 | D6 | GPIO5 | Engineered BTS7960 input; external fail-low gate/pull-down mandatory |
| HX711 DOUT | GPIO16 | D0 | GPIO16 | 3.3 V-safe output only |
| HX711 SCK | GPIO15 | D8 | GPIO15 | ESP8266 boot strap: must be low at reset |
| Inside backup DHT11 | GPIO0 | D3 | GPIO4 | ESP8266 boot strap: must be high at reset |
| Outside DHT11 | GPIO3 | RX | GPIO6 | NodeMCU TX-only serial; disconnect DHT data from RX during upload |
| TFT SCK | GPIO14 | D5 | GPIO12 | Write-only software SPI |
| TFT MOSI | GPIO13 | D7 | GPIO11 | Write-only; NO MISO connection |
| TFT DC | GPIO2 | D4 | GPIO10 | ESP8266 boot strap: must be high at reset |
| TFT CS | tied low (no GPIO) | — | GPIO13 | Dedicated TFT bus; NodeMCU must not share this always-selected bus |
| TFT RESET | board reset, no GPIO | RST | GPIO14 | Verify reset and panel logic requirements |
| TFT MISO / SDO | **not connected** | — | **not connected** | Do NOT put TFT MISO on NodeMCU GPIO12: that is heater PWM |
| Serial TX | GPIO1 | TX | Board USB CDC | Boot token/AP credentials printed locally; protect physical access |

**NodeMCU USB-UART electrical conflict:** GPIO3 is physically connected to the carrier's
USB-UART transmitter. TX-only firmware does **not** tri-state that external chip. During
normal DHT use, isolate/tri-state the bridge TX path with a reviewed carrier/buffer/modification;
unplugging a cable or closing Serial Monitor is not proof of isolation. Disconnect DHT data
for uploads. This full map is not a drop-in harness for an unmodified stock NodeMCU.

Full NodeMCU hardware mode requires `AGRIDRY_ACK_BOOTSTRAP_PINS=1` after reviewing the
bootstrap and RX conflicts. Software cannot fix a pin held at the wrong level before boot.
Use the S3 map for new hardware where possible. Full and lite maps are **not interchangeable**.

## Shared I²C bus

| Device | Default 7-bit address | Notes |
| --- | --- | --- |
| PCF8574 keypad (PCF1) | `0x20` | P0–P3 rows, P4–P7 columns |
| PCF8574 I/O (PCF2) | `0x21` | Separate address; active polarities below |
| SHT30 / SHT31 | `0x44` | Chamber primary; protocol handled by Adafruit SHT31 library |
| DS3231 | `0x68` | RTC trust requires valid clock / no lost-power indication |
| AT24C32 | `0x57` | Module address straps vary; verify 4 KB device/page behavior |

PCF8574A modules use a different address range; configure actual addresses explicitly.
Some modules have 5 V pull-ups or unsuitable battery chargers. Do not connect a 5 V-pulled
bus to an ESP. Address ACK alone does not verify chip identity, capacity or reliable writes.

## PCF2 I/O contract

| Bit | Direction / active level | Intended role |
| --- | --- | --- |
| P0 | Output, **HIGH enables** | Engineered heater R_EN + L_EN enable stage; OFF low |
| P1 | Output, **HIGH enables** | Engineered L298N exhaust-fan enable stage; OFF low |
| P2 | Output, **LOW sounds** | Buzzer through suitable driver; not a load driven directly from PCF |
| P3 | Input, **LOW = door closed** | Closed door grounds input; open/broken wire must read high |
| P4 | Input, **LOW = airflow asserted** | External proof switch grounds only when circulation is proven |
| P5–P7 | Released high / unused | Do not attach unreviewed loads |

Inactive latch byte is `0xFC`: P0/P1 low, buzzer off, inputs released high. PCF ports power up
quasi-bidirectional high **before firmware runs** and have weak source capability. Use a
reviewed fail-low enable/buffer design and proper hardware biases; do not drive power stages,
relay coils, fan motors or a bare buzzer directly from the expander. Heater PWM and enable
must both be safe at boot/reset/brownout, including when MCU and driver supplies sequence differently.

## Drivers and independent protections

BTS7960 use here is one-direction PWM: RPWM from the listed GPIO, LPWM held inactive,
and both enables gated by PCF2 P0 through a reviewed stage. Exhaust fan uses a fixed reviewed
L298N direction and P1 enable. Verify jumper settings, logic thresholds, flyback/decoupling,
ratings and off-state behavior for the actual boards. No driver/module rating is assumed by
firmware. Never power a motor/heater from GPIO or a NodeMCU regulator.

Circulation fan 2 has **external permanent power** and is not commanded or measured by the
MCU. The airflow proof input is additional instrumentation, not a substitute for independent
thermal cutoffs, a hardwired door interlock, fusing or emergency isolation. No mains/heater
power terminals are prescribed by this repository.

See [S3 PCF details](PINS-S3-PCF2.md), [S3 netlist](WIRING-S3-PCF.txt),
[logic diagram](wiring-diagram.svg) and [commissioning](../production/commissioning.md).
