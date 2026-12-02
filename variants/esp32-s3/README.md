# ESP32-S3 variant notes

The `esp32s3` environment in [platformio.ini](../../platformio.ini) uses PlatformIO's existing
`esp32-s3-devkitc-1` board definition, not a fabricated custom board JSON. The generic target
provides an 8 MB-flash baseline; confirm the actual module marking, flash size, PSRAM type,
carrier routing and USB connection before flashing. Do not enable PSRAM modes for hardware
that does not have matching memory.

The disarmed [hardware config example](../../production/local_config.example.h) uses:

| Signal | Example SoC GPIO |
| --- | --- |
| Chamber DHT22 | 4 |
| Ambient DHT22 | 5 |
| Fan driver logic input | 6 |
| Optional heater driver logic input | 7 |

These are examples only, not a pinout for every S3 board. The starter allowlist permits
GPIO4–18 for configured sensor/driver signals; your carrier can impose additional restrictions.
Avoid native USB GPIO19/20, strapping pins and flash/PSRAM pins unless the exact design has
been reviewed. External devices must never drive 5 V into ESP32-S3 GPIOs.

The PlatformIO build enables native USB CDC (`ARDUINO_USB_CDC_ON_BOOT=1`,
`ARDUINO_USB_MODE=1`). A board using a separate USB-UART bridge can require different console
settings/port selection. On some boards the initial upload needs the manufacturer's documented
BOOT/RESET procedure. Do not change actuator permission to troubleshoot a serial connection.

For Arduino IDE export, select a matching S3 board and memory configuration and enable USB
CDC if using native USB. See [Arduino IDE instructions](../../arduino-ide/README.md) and
[hardware safety](../../docs/hardware.md).
