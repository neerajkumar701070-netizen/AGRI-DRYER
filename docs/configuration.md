# Configuration

## Default: safe demonstration mode

Both environments in [platformio.ini](../platformio.ini) compile the same source with:

| Setting | Default |
| --- | --- |
| `AGRIDRY_SIMULATED_SENSORS` | `1` |
| `AGRIDRY_ENABLE_OUTPUTS` | `0` |
| `AGRIDRY_ENABLE_HEATER` | `0` |
| All sensor/output GPIOs | `-1` (unassigned) |
| Target / over-temperature fault | 40 °C / 55 °C (demonstration values) |
| Temperature hysteresis | 2 °C |
| Ventilation RH / RH hysteresis | 70% / 5 percentage points |
| Absolute-humidity advantage | 0.5 g/m³ |
| Sensor interval / stale timeout | 2,500 / 10,000 ms |
| Maximum session duration | Six hours, then a latched fault |

No actuator pins are configured or written in the default build. The status can still show
`fan_requested: true`; that is a simulated logical request, **not** an energized fan.

## Read real sensors before considering outputs

With all actuator power disconnected:

```sh
cp production/local_config.example.h src/agridry/local_config.h
pio run -e esp8266
# Or use -e esp32s3 for your ESP32-S3.
```

The copied file uses real DHT22 readings but keeps `AGRIDRY_ENABLE_OUTPUTS` and
`AGRIDRY_ENABLE_HEATER` at **0**. Review its example GPIOs against
[hardware.md](hardware.md). Use USB to flash your selected board and verify plausible
chamber/ambient readings, sensor placement, disconnect faults, and recovery. Never flash
ESP8266 firmware onto an ESP32-S3 or vice versa.

The local header is ignored by Git; configuration can differ per physical device. Archive
reviewed device configurations separately with appropriate access control. If a local header
already exists, **do not overwrite it blindly**. A clean checkout always builds simulated,
disarmed firmware. Rebuild/upload after changing settings; serial commands cannot change
configuration or persist actuator permission.

## Output permission is a separate, deliberate decision

Only after completing the [commissioning checklist](../production/commissioning.md), review
setting `AGRIDRY_ENABLE_OUTPUTS` to `1` in the local header. This permits the fan output and
holds a configured heater pin inactive. Heating still requires the separate
`AGRIDRY_ENABLE_HEATER=1` permission, a supported heater GPIO, and independent hardware
protections. These switches do not constitute a production safety approval.

Set `AGRIDRY_FAN_ACTIVE_HIGH` and `AGRIDRY_HEATER_ACTIVE_HIGH` to `0` only for verified
active-low driver inputs. Test reset/boot/disconnect behavior without load power. No firmware
can ensure a safe output before it is executing or detect a welded relay without feedback.

Compile-time checks reject simulated sensors with physical outputs, unsupported/overlapping
configured pins, non-boolean switches, and an unrealistically short freshness timeout. The
portable controller also rejects invalid numeric control settings by latching a configuration
fault; it never starts a session with invalid configuration.

All threshold macros are listed in
[src/agridry/config.h](../src/agridry/config.h) and the example local header. The temperature
and humidity values are engineering examples requiring crop-specific validation, not
recommendations for a real drying batch. Intervals must be positive and less than 2³¹ ms;
the stale timeout must allow at least two sample intervals.

## ESP32-S3 memory and USB

The generic DevKitC-1 target is not a promise that every S3 board has the same flash or PSRAM.
Review [the variant notes](../variants/esp32-s3/README.md) before changing memory settings.
The PlatformIO S3 environment enables native USB CDC. A UART-connected board may need a
different console/upload selection and a manually selected port.

## Arduino IDE

Use [the exporter](../arduino-ide/README.md). It deliberately excludes local device settings;
the exported sketch starts simulated and disarmed even when the source checkout contains a
local hardware header. Configure the exported `src/agridry/local_config.h` explicitly only
after repeating the same hardware review.

## Test isolation

Host-double tests define `AGRIDRY_IGNORE_LOCAL_CONFIG` to test known profiles independently
of a developer's local header. This is a test-only build option, not an actuator interlock.
Real PlatformIO/Arduino builds use the local header when it exists.
