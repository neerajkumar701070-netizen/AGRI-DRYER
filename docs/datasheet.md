# AgriDry hardware capability notes / BOM

**This is a project integration sheet, not a manufacturer datasheet or certified equipment
rating.** Quantities describe the full reference adapter, not a finished product BOM.
Verify genuine part data sheets, module schematics, logic levels and ratings for procurement.

| Quantity | Component | Firmware role / integration limitation |
| --- | --- | --- |
| 1 | ESP8266 NodeMCU v2 OR ESP32-S3 DevKitC-1 | Wi-Fi MCU; use exact board profile; S3 recommended for GPIO headroom |
| 1 | HX711 + suitable load cell/mechanics | Raw signed 24-bit weighing, tare/reference calibration; no universal scale capacity specified |
| 1 | SHT30/SHT31 | Primary chamber temperature/RH on I²C `0x44`; Adafruit SHT31 protocol driver |
| 2 | DHT11 | Inside fallback + outside air; accuracy/response limits must be assessed for the process |
| 2 | PCF8574/compatible | Keypad + I/O enable/proof inputs; verify 3.3 V-safe bus and output buffering |
| 1 | 4×4 matrix keypad | Shared local batch commands and confirmations |
| 1 | ILI9341 320×240 TFT | Write-only software SPI text/status; no touch/SD driver |
| 1 | DS3231 | UTC clock with lost-power check; no claim of calibrated clock accuracy |
| 1 optional | AT24C32 4 KB | Dual-bank CRC session/history; address/page size must match; RAM fallback without it |
| 1 | BTS7960 interface/module | Commanded 2 kHz/10-bit heater PWM, separate enable; no current/power measurement |
| 1 | L298N interface/module | Exhaust enable and fixed reviewed direction; no speed feedback |
| 2 | Suitable fans | One controlled exhaust, one externally powered circulation; ratings are design-specific |
| 1 | Airflow proof switch | Low only when proven; independent heat permission requires it; no switch self-test |
| 1 | Door contact/interlock | Low only when closed; independent physical power interlock also required |
| 1 | Driven buzzer | Alarm through appropriate driver, not a bare PCF load |
| Design-specific | Nichrome/heater, solar/charge/battery/power system | **Not electrically sized or certified by this code** |
| Design-specific | Independent thermal limiter, fuses, disconnect, enclosure, wiring | Mandatory installation engineering, outside software control |

No 500 W/550 W rating, production throughput, food-safety target, energy saving or actual
sensor uncertainty is claimed. The reference repository used a different incense dryer;
its component/power/temperature numbers are not AgriDry design approval.

Software ranges, timing and storage capacity are documented in [PARAMETERS.md](PARAMETERS.md).
Physical routing is in [PIN-MAP.md](PIN-MAP.md). Review
[third-party notices](../THIRD_PARTY_NOTICES.md) and
[commissioning](../production/commissioning.md) before distributing or building equipment.
