# Operating a full-profile batch

## Session sequence

1. **Setup:** independently measure IM, choose crop-reviewed FM/setpoint and save recipe.
   Example defaults are not validated coffee guidance. Check scale calibration, stable load,
   fresh inside/outside sensing, door, I/O, airflow and independent protection.
2. **Start:** explicit action locks W0. IM/FM cannot change during the batch. Heater/fan
   commands remain zero if compile-time permissions are off. Setpoint can be adjusted live.
3. **Drying:** observe readings, progress and ETA. The initial ETA assumption is labeled;
   the later rolling regression is still only a forecast. Stop investigating a sudden mass
   change rather than trusting it as water loss.
4. **Pause:** operator pause or an open door removes heat and pauses active time. Closing
   the door, repairing instruments or resetting a fault does not resume. Inspect, then resume
   deliberately. Cool-down fan requests may remain when conditions warrant them.
5. **Model target reached:** stable calibrated mass ≤ target for 60 continuous seconds with
   the door closed. Instability, an above-target sample or pause breaks confirmation. Alarm
   sounds, heating stops. Check actual product moisture independently.
6. **Continue lower:** choose a strictly lower FM (not below 5%) whose resulting mass target
   has not already been reached. Original W0/dry matter remain locked. Or choose Finish.
7. **Finish:** allowed while drying/paused/target reached; early finish does not force 100%
   progress or certify product dryness. Download CSV and document independent product results.
8. **New batch:** confirm log export, then clear retained history and return to setup. Verify
   the actual empty tray/load and measurements again. Old EEPROM bytes are not securely erased.

## Keypad: same actions, local interface

Standard 4×4 layout: `1 2 3 A / 4 5 6 B / 7 8 9 C / * 0 # D`.

| State | Keys |
| --- | --- |
| Setup | `A` initial moisture; `B` final target; `C` air setpoint; `*` arm empty tare; `#` reference calibration; `D` start |
| Drying / paused | `A` pause / resume; `C` air setpoint; `D` then `D` again within 5 s to finish |
| Target reached | `A` enter lower FM; `B` finish |
| Finished | `D` arm new batch, then `#` confirms |
| Fault | `#` attempts safe reset; good readings alone do not reset |
| Value/confirmation entry | Digits enter value, `*` decimal, `D` backspace, `#` confirm, `C` cancel |

Any accepted key observation silences the alarm; that does not clear a fault. Value entry
still uses state/range checks. Do not hold/mash keys to force acceptance. Only one key is
recognized; simultaneous keys are ignored. The TFT gives values/state/fault and prompts,
not the full web chart. Keypad/serial are trusted physical access paths, not token-authenticated.

## Dashboard and records

The page polls status every 2 s and history every 30 s; choose weight or temperature chart.
CSV includes retained instrument values, commanded heater duty and **estimated** moisture.
UTC may be unavailable; active seconds are separate from wall time. The external clock can
be synchronized from the browser if authorized; bad RTC time does not change safety timers.

64 history entries are retained with interval-doubling compaction. Older samples and some
transitions are thinned, not interpolated. RAM-only mode loses everything on power loss.
Export before New batch; there is no multi-batch archive or cloud backup.

## Faults, power interruptions and emergency behavior

Faults latch the first reason. Resolve the cause and cool all chamber instruments to ≤53 °C;
reset returns a batch to **paused**. Resume is a separate action requiring ready interlocks.
Power recovery also pauses and waits for new live samples. Review the load and history,
clock/storage state and independent protections before considering resume.

Use a real physical disconnect in an emergency. Closing the browser, losing Wi-Fi, pressing
Pause/Finish, or enabling a software fault is not a guaranteed interruption of hazardous power.
Never leave prototype heating unattended. See [troubleshooting](troubleshooting.md).
