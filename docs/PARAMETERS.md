# Full-profile parameters

Engineering defaults from `src/agridry/full/{session,scale,journal,config}.*`.
**Not a validated coffee-processing recipe, equipment rating or safe-storage specification.**
Lite uses different values; see [lite-profile.md](lite-profile.md).

## Recipe and mass model

| Parameter | Default / allowed range | Notes |
| --- | --- | --- |
| Initial moisture IM | 55%; 5–90% wet basis | Independently measure representative product; not inferred from air RH |
| Final model target FM | 11%; 5–20%, strictly below IM | Continue must be below the previous FM and current modeled moisture |
| Air setpoint | 40 °C; 30–50 °C | Must remain more than 2 °C below software high limit |
| Starting mass | Locked on start | Stable, calibrated 50–50,000 g; actual load-cell capacity may be MUCH LOWER |
| Dry matter | `W0 × (1 − IM/100)` | Constant-solids assumption |
| Target mass | `dry matter / (1 − FM/100)` | No tolerance added to the target; continuous stable confirmation required |
| Estimated moisture | `(W − dry matter)/W × 100` | Unavailable below dry matter; not a moisture-meter reading |
| Progress | `(W0 − W)/(W0 − target) × 100` | Display-clamped 0–100%; finish does not force 100% |
| Target confirmation | 60,000 ms continuous | Stable, door closed, weight ≤ target; breaks on instability/pause/above-target |
| Load-change fault | Below dry matter −5 g or above `W0×1.15 + 50 g` | A coarse plausibility check, not removal/spillage detection |

## Safety and instruments

| Parameter | Default | Behavior |
| --- | --- | --- |
| Software over-temperature | ≥55 °C | Any fresh chamber sensor may trip; never rely on this instead of a thermal cutoff |
| Reset temperature | ≤53 °C | Fresh/valid instruments, load/interlocks also required; reset never resumes |
| Environment interval / freshness | SHT 2.5 s, DHT 5 s / 10 s | Outdoor DHT is required; chamber SHT falls back to inside DHT |
| Scale freshness | 2,000 ms | Disconnect is not hidden by reusing a previous value |
| I/O poll / freshness | 100 / 500 ms | PCF read failure inhibits PWM immediately when observed |
| Door close debounce | 300 ms | Opening is acted on at next sample without an opening debounce |
| Maximum active session | 24 hours | Latched fault, not successful completion; paused time excluded |
| No-temperature-rise | 15 min at ≥90% demand with <1 °C rise | Enabled only for physically permitted heating |
| Airflow input | PCF2 P4 low = asserted | Required for physical heat; no tachometer or sensor self-test |
| HX711 filter | 8 samples; trimmed min/max when ≥4 | Signed 24-bit saturation check |
| Scale stability | Raw spread / abs(factor) <5 g for 3 s | Filter window is 8 samples; not a certificate of load-cell accuracy |
| Raw tare acceptance | 8 samples, spread ≤1,000 counts | Empty scale and isolated actuator power must be confirmed by the operator |
| Reference calibration | 1–50,000 g, delta ≥100 counts | Supports negative factors; repeatability must be independently checked |
| Saturation / overload | Raw ≤−8,388,000 or ≥8,388,000; mass >50 kg | Software ceilings do not increase physical scale/driver ratings |

## Regulation, forecast and retention

| Item | Setting |
| --- | --- |
| Heater PI | Kp=30, Ki=0.15; integral 0–100, integrated only within ±2 °C; output 0–100% |
| Physical PWM | 2 kHz, 10 bit (0–1023); fixed safe-low initialization |
| Thermal fan hysteresis | ON at setpoint+2 °C; OFF at/below setpoint+0.3 °C |
| Humidity fan hysteresis | ON at RH≥85% and AH advantage≥0.5 g/m³; OFF at RH≤75% or AH advantage≤0 |
| Scheduled exhaust | OFF 120–480 s, ON 30–120 s; pseudorandom timing, reset across pauses |
| ETA regression | Up to 32 stable points, ≥30 active s apart, ≥5 points and ≥120 s span |
| Regression validity | Negative slope ≥0.5 g/hour and fitted loss ≥5 g; current scale stable and last point ≤90 active seconds old; otherwise unavailable |
| Initial ETA fallback | 1.5% starting mass/hour, explicitly labeled assumption, not a measured rate |
| Log sampling | Starts at 300 s; doubles after each compaction; phase changes also logged |
| Storage | Two 64-record banks ×28 bytes + two 128-byte headers =3,840 /4,096 bytes |
| Compaction | Keep first, alternate interior samples and most recent; 64→33 records, then append |
| Calibration storage | 24-byte CRC record in internal flash/emulated EEPROM |
| Status / UI polling | Serial 5 s; dashboard status 2 s / history 30 s |
| TFT work | At most one changed 320×18 pixel row per 75 ms |
| Keypad scan/debounce | At most one scan/40 ms; stable candidate ≥40 ms; no held-key repeat |
| Alarm | Patterned buzzer; manually silenced or after 10 minutes |
| Shared command rate limit | 300 ms on the embedded application; not a hard-real-time guarantee |
| Wi-Fi retry / fallback | 30 s station reconnect attempt / 30 s to fallback AP |

Software limits are separate from component datasheet ratings and crop-process limits.
Changing them requires code review, tests and new commissioning evidence. See
[architecture](architecture.md), [storage](storage.md) and [hardware](hardware.md).
