# Architecture and safety states

AgriDry has two intentionally separate profiles. This page describes **full** (`*-full`).
The small serial-only implementation is documented in [lite-profile.md](lite-profile.md).

## Layers and ownership

| Layer | Maintained source | Responsibility |
| --- | --- | --- |
| Session | `src/agridry/full/session.*` | Portable C++11 state machine, PI/fan demands, mass model, rolling regression, limits |
| Scale | `scale.*` | Portable HX711 raw filtering, stability, tare, reference calibration and freshness |
| Storage | `journal.*` | Portable byte codecs, CRC32, dual-bank history/session recovery and compaction |
| Protocol | `commands.*`, `status.*` | Shared action validation, fixed-buffer schema-2 status, history and CSV |
| Application | `device.*` | Safety service, command dispatch, transitions, alarms, serial/keypad UI and storage cadence |
| Hardware | `hardware.*`, `config.h` | GPIO, PCFs, sensors, TFT, RTC, EEPROM, simulated adapter and build permissions |
| Network | `network.cpp` | Local HTTP routes, authorization, station/AP recovery; no cloud dependency |
| Dashboard | `web/` → generated `dashboard.h` | Relative-URL client, human confirmations, plotting and disabled/offline UI states |
| Desktop demo | `demo/full_simulator.cpp`, `scripts/run_dashboard.py` | Real portable core, synthetic instruments, no physical I/O |

`src/main.cpp` includes Arduino's entry declarations before providing `setup`/`loop` and
selects a build profile. Arduino export generates a wrapper around the same maintained
sources. No alternate control algorithm is hidden in the browser or export.

## Full state machine

| State | Entry and valid exits | Heater / fan demand |
| --- | --- | --- |
| `setup` | Boot/new batch; edit recipe/calibration; `start` needs healthy fresh instruments, stable calibrated load ≥50 g, door/I/O and (if heating armed) airflow | Both off |
| `drying` | Explicit start/resume/continue; pause/door → paused; confirmed model target → target reached; finish → finished; faults → fault | PI heater; scheduled, thermal or humidity ventilation |
| `paused` | Operator, door, power recovery or successful reset; explicit resume only after readiness; finish allowed | Heater off; cooling fan request if door closed and chamber ≥ setpoint+2 |
| `target_reached` | Weight at/below model target, stable, door closed for 60 **continuous** seconds; continue to strictly lower FM or finish | Heater off; cooling may be requested on a following safety pass |
| `finished` | Explicit operator finish, even before target; export then prepare new batch | Both off; over-temperature monitoring remains |
| `fault` | First abnormal condition latched; resolve cause, fresh/cool/valid readings and explicit reset | Heater off; cooling fan only with fresh healthy I/O and closed door |

A good reading never resets a fault. Reset with a batch returns to **paused**, not drying;
without a batch it returns to setup. Power restoration of an interrupted batch also pauses
and waits for genuinely fresh samples. A reboot never authorizes heating. Restored records
are not promoted into live readings. A saved fault is recovered as an interrupted paused
session requiring inspection; the original fault code is not preserved in the session header.

Opening a door inhibits heat immediately when sampled and pauses the session. Closing it
requires a 300 ms debounce and **does not resume**. Software cannot sample a door while the
MCU is frozen: use a physical series interlock for hazardous loads.

## Mass model and forecast

`dry matter = W0 × (1 − IM/100)`; `target = dry matter ÷ (1 − FM/100)`.
Starting mass is locked at start. Current estimated moisture is `(W − dry matter)/W × 100`.
Only water loss is assumed: removed/spilled beans, tray contact, drift and wrong IM invalidate
the model. Values below physical dry matter are not clamped into a false moisture result.

ETA uses least-squares slope over up to **32 stable mass samples**, 30 active seconds apart,
with at least five samples/120 seconds and ≥5 g fitted loss. The window resets on pauses,
resume/continue and power recovery. Before a fit is possible, the explicitly labeled initial
assumption is 1.5% of starting mass/hour. Once a window is available, plateau/gain or inadequate
loss gives no forecast. An unstable current reading or a fit with no point in the last 90 active seconds also withholds ETA. Neither model predicts food safety or proves a crop is dry.

## Regulation and output permissions

- PI: proportional gain 30 percentage points/°C, integral gain 0.15 percentage points/(°C·s),
  integral limited 0–100 and updated only within ±2 °C error; requested duty is 0–100%.
- Thermal ventilation latches at setpoint+2 °C, releases at setpoint+0.3 °C. Heat request
  is zero at/above setpoint+2 °C.
- Humidity ventilation latches at inside RH ≥85% and absolute-humidity advantage ≥0.5 g/m³;
  releases at inside RH ≤75% or no advantage. Absolute humidity is an air-sensing heuristic.
- Pseudorandom ventilation schedule: OFF 120–480 s, ON 30–120 s. It is not a measured airflow
  or energy-optimization strategy. Fan 2 is externally powered; heater permission requires
  a separately wired airflow proof switch, not the exhaust fan command.
- Physical heater PWM is 2 kHz, 10-bit. Both `FULL_OUTPUTS` and `FULL_HEATER`, physical mode,
  fresh healthy I/O, closed door and asserted airflow must permit it. Permissions are never
  writable from the browser. A fan/heater percentage is a **command**, not measured power.

## Timing, liveness and storage

The loop checks old timestamps **before replacing samples**, applies safe demands, acquires
new samples, rechecks, and applies again. `serviceSafety()` also runs between batches of
streamed history/CSV rows. Serial work and TFT updates are bounded; at most one small TFT
row is repainted per call. Heater duty is removed before EEPROM/flash operations, including
compaction. After a slow operation, old-sample freshness is checked before heat returns.

Unsigned elapsed-time checks tolerate ordinary `millis()` rollover. Continuous service and
reasonable loop latency are assumptions, not hard-real-time guarantees. Synchronous HTTP,
I²C, software SPI, flash, and sensor libraries can block; checking afterward cannot retroactively
interrupt a stuck-on output. Independent thermal/airflow/power isolation is mandatory.

History is a **64-record dual-bank, multi-resolution journal**, not an unlimited audit trail.
See [storage](storage.md) for commit order, compaction, degraded RAM mode and wear limitations.

## Fault boundaries

High temperature ≥55 °C trips even if a backup chamber sensor is the hotter instrument.
Active/recovered sessions check invalid/stale environment, scale/I/O failure, overload,
implausible load change and 24 active-hour timeout. Physical heating also checks airflow
and 15 minutes of high demand without ≥1 °C rise. First fault is preserved until a successful
reset; reset requires ≤53 °C and valid load/interlocks. Maximum duration is a **fault**, not
successful completion. [Parameters](PARAMETERS.md) list exact ranges and intervals.

See [logic system](design-system.svg), [code layers](design-code.svg),
[workflow](design-workflow.svg), [risk register](../compliance/risk-register.md) and
[commissioning](../production/commissioning.md). No software mitigation guarantees the actual
fan, relay, heater, crop, battery or power electronics are safe.
