# Architecture

## Layers

1. `src/agridry/controller.*` is portable C++11. It accepts timestamped samples and explicit
   commands and returns logical fan/heater requests. It performs no GPIO, networking, or I/O.
2. `src/agridry/telemetry.*` serializes a bounded JSON object into a caller-owned buffer.
3. `src/agridry/firmware.cpp` adapts the controller to Arduino, two DHT22s (or synthetic
   samples), serial input, GPIO polarity, and `millis()`.
4. `src/main.cpp` supplies PlatformIO's `setup()`/`loop()`. The Arduino exporter generates a
   sketch wrapper around the same shared sources instead of maintaining a second controller.

See the [conceptual system diagram](../media/system-blocks.svg). There is no cloud dependency
and no Wi-Fi service in this release.

## State machine

| State | Entry / exit | Logical actuator requests |
| --- | --- | --- |
| `idle` | Boot, `stop`, or successful `reset`; explicit `start` with healthy sensors enters `running` | Both off |
| `running` | A fresh valid sample is required; `stop` returns to idle | Hysteretic ventilation; optional heating |
| `fault` | Invalid configuration/sample, stale sample, chamber over-temperature, or maximum run time | Heater off, fan on as a cooling request |

A fault is **latched**. New good samples do not clear it; the first fault reason is retained.
`stop` cannot bypass it. `reset` requires valid fresh readings and chamber temperature at or
below `maximumC - temperatureHysteresisC`. Reset returns to **idle**, not running. A configuration
fault requires a corrected build. There is intentionally no `complete` state: product moisture
is not measured.

Fault checks apply to available samples even in idle. Before the first sample, `start` is
rejected without energizing anything. The loop checks stale data **before** replacing an old
sample, so a long loop delay is not hidden by a subsequent successful acquisition.

## Ventilation and optional heating

The default target is 40 °C with a 2 °C temperature hysteresis. Thermal ventilation turns on
at 42 °C and stays on until at most 38 °C. The independent example high-temperature fault is
55 °C. These are software demonstration values, **not crop-process recommendations**.

Humidity ventilation starts when chamber RH is at least 70% and the estimated chamber
absolute humidity exceeds ambient absolute humidity by at least 0.5 g/m³. It stays latched
until chamber RH is at most 65% or the humidity advantage disappears. Thermal ventilation can
still run when ambient air is wetter; it is not a guarantee that ventilation will cool a
chamber under all environmental conditions.

Absolute humidity uses a Magnus saturation-vapour-pressure approximation. The calculation is
a heuristic based on uncertain air measurements, not bean-moisture metrology. Sensor placement,
condensation, airflow, lag, and calibration can all invalidate its usefulness in a real dryer.

When expressly permitted, auxiliary heat turns on at/below target minus hysteresis, off at
or above the target, and off whenever the fan is requested. Heater permission is false by
default. Solar heat itself cannot be turned off by this software.

## Timing and interlocks

- Samples: every 2,500 ms; default freshness timeout: 10,000 ms.
- Telemetry: every 5,000 ms, plus after recognized serial commands.
- Maximum run time: six hours by default, then a fault, not successful completion.
- Unsigned elapsed-time subtraction handles `millis()` rollover. Configurable intervals
  must be nonzero and less than 2³¹ ms. The design assumes the loop is serviced normally;
  arbitrarily long suspension or a failed MCU is outside its guarantees.
- Serial parsing accepts at most 31 printable bytes per command and reads at most 32 bytes
  per loop, discarding an entire overlong/malformed command until its newline.
- Simulated sensors and enabled physical outputs are an invalid build combination.
- Real sensors require distinct allowed GPIOs. Configured output pins must not overlap.
- Physical output initialization writes the inactive level before `pinMode(OUTPUT)`;
  configured but disabled heater outputs are held inactive when output mode is enabled.

## Limits of software safety

A cooling **request** is not fan feedback. `fan_output`/`heater_output` describe commanded
logical states, not measured relay contacts, airflow, or actual heating. With outputs disabled,
all actual output commands stay false, including in faults. MCU boot/reset pins can float;
software cannot prevent welded relays, blocked airflow, fire, dead batteries, or sensor bias.
Use independent hardware protections and complete the
[commissioning checklist](../production/commissioning.md). Never use a serial `stop` command
as a physical emergency disconnect.
