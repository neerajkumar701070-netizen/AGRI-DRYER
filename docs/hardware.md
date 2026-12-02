# Hardware integration — prototype only

This is a **logic/instrumentation guide, not a mains or heater-power schematic**. Isolate
load power until qualified review, fault testing and installation-specific commissioning are
complete. Software cannot limit passive solar heat or interrupt a welded driver.

## Supported full-profile instrument set

- ESP8266 NodeMCU v2 **or** ESP32-S3 DevKitC-1, with the corresponding `*-full` build.
- HX711 and a mechanically suitable load cell/tray, calibrated using a known reference mass.
- SHT30/SHT31 chamber primary; inside DHT11 backup; outdoor DHT11 required for humidity-aware
  ventilation. DHT11 precision/response limits may make it unsuitable for the intended process.
- Two PCF8574 expanders: 4×4 keypad and I/O interlocks/enable stages.
- ILI9341 320×240 TFT, write-only software SPI; no touch/SD/MISO driver is implemented.
- DS3231 UTC clock; optional AT24C32 4 KB session/history storage on the same I²C bus.
- Engineered BTS7960 PWM heater interface and L298N exhaust-fan interface, both **disarmed
  by default**; separate externally powered circulation fan and external airflow proof switch.
- Driven buzzer; independent thermal cutoff/limiter, door isolation, emergency disconnect,
  appropriately rated fusing, cabling, enclosure and solar/battery protection.

Read the [exact pin map](PIN-MAP.md), [S3 netlist](WIRING-S3-PCF.txt) and
[component capability notes](datasheet.md). None specifies a safe heater wattage or load-cell
capacity. Example software ceilings do not change the actual hardware ratings.

## Electrical interfaces

Keep ESP inputs within 3.3 V limits. Verify every breakout's pull-up rails and output levels;
“5 V power compatible” does not mean “3.3 V-safe data.” Use appropriate bidirectional I²C
level translation if the reviewed design requires it. Do not let parallel module pull-ups
overload bus devices. The code uses 100 kHz I²C and a 32-byte-page AT24C32 write contract.

PCFs are not power drivers. Use reviewed buffers/inverters and inactive hardware biases for
the chosen enable polarity. Their power-up state is released high, which can assert an
active-high enable until firmware takes control. Direct PWM is initialized low, but hardware
must also guarantee a safe unpowered/reset state. Enable gating must not defeat a physical
door/thermal interlock. Verify driver behavior at boot, upload, reset and brownout without load power.

The full NodeMCU map uses RX/GPIO3 for outdoor DHT. Its USB-UART bridge can still drive
that net even with TX-only firmware. A reviewed hardware isolation/tri-state arrangement
for bridge TX is required during normal sensor use, and DHT data must be disconnected for
upload. Do not assume closing the serial monitor or unplugging USB solves a powered bridge
conflict. An unmodified NodeMCU carrier may be unsuitable; prefer ESP32-S3 for a new build.

Do not connect TFT SDO/MISO to NodeMCU D6/GPIO12: that pin is **heater PWM** in the full map.
The NodeMCU TFT uses dedicated write-only software SPI with CS tied low. Check reset/backlight
power separately; backlights and motors must not be powered directly from GPIO.

Many DS3231/AT24 modules include a battery charging circuit. Review cell chemistry and the
module circuit before inserting a non-rechargeable coin cell. Do not assume every module
contains a genuine 4 KB AT24C32 or the default `0x57` address. Readback verifies writes, not
component authenticity or EEPROM endurance.

## Mechanical and process interfaces

Weighing must isolate the product/tray from cabinet walls, hoses, fan vibration and thermal
expansion. Tare with the cabinet empty in its normal mechanical configuration; verify
reference masses across the operating range and after thermal soak. Do not tare away real
product, tray contact or scale drift. A physically unsuitable scale can produce plausible
but false drying progress.

Place sensors to characterize representative crop conditions, not just the heater outlet.
Air RH and mass loss do not establish bean moisture, water activity, microbial reduction or
storage stability. Establish independent product sampling, hygiene and crop-specific
thermal/airflow limits. The reference repository's incense recipe is not applicable.

## Lightweight hardware is different

The `esp8266` / `esp32s3` **lite** environments use two DHT22s and serial control only.
They do not use the full pin map, PCFs or HX711. See [lite-profile.md](lite-profile.md), not
an accidental mixture of the two configurations.

Every hardware checklist remains open until supported by measurements for an exact board,
configuration, firmware commit and installation. Start with
[commissioning.md](../production/commissioning.md), never with a powered heater test.
