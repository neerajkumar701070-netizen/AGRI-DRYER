# ESP32-S3 variant

`esp32s3-full` is the recommended **new full-hardware** starting point. `esp32s3` remains the
lite two-DHT22 environment; their maps are deliberately different. The actual supported
platform baseline is `espressif32@6.9.0` / Arduino core **2.0.17**, generic
`esp32-s3-devkitc-1` (8 MB flash baseline). Verify the physical module, PSRAM, carrier and USB;
never enable a guessed PSRAM mode or flash firmware for a different chip.

## Full map

I²C SDA8/SCL9, heater PWM5, HX711 DOUT16/SCK15, DHT11 inside4/outside6,
TFT software SPI MOSI11/SCK12/DC10/CS13/RESET14 (no MISO). PCFs default 0x20 and 0x21.
See [PIN-MAP](../../docs/PIN-MAP.md), [PCF2 details](../../docs/PINS-S3-PCF2.md) and
[S3 logic netlist](../../docs/WIRING-S3-PCF.txt); those include polarities and boot-level hazards.
The [full config example](../../production/full_config.example.h) keeps outputs/heater **0**.

## Lite map

Chamber DHT22 GPIO4, outside DHT22 GPIO5, fan example6, heater example7. This is the separate
[lite profile](../../docs/lite-profile.md) using
[local_config.example.h](../../production/local_config.example.h). Do not connect it using
the full HX711/PCF map or copy full config macros into lite.

All signals must be 3.3 V-safe. The full map leaves native USB GPIO19/20 untouched; exact
carrier restrictions still apply. Physical output enable is not electrical isolation.

## USB and Arduino IDE

The PlatformIO S3 flags enable `ARDUINO_USB_CDC_ON_BOOT=1`, `ARDUINO_USB_MODE=1` for native
USB CDC. Some carriers use a separate UART bridge, needing different console/port choices.
Follow the manufacturer's BOOT/RESET upload procedure if required; do not change actuator
permission to troubleshoot USB. Newer Arduino 3.x LEDC APIs are not the pinned baseline.

[Arduino export](../../arduino-ide/README.md) selects full/lite in a shared generated profile
header and deliberately omits private hardware/Wi-Fi settings. Keep load power disconnected
for initial builds/uploads and follow [commissioning](../../production/commissioning.md).
