# Local HTTP, serial, history and CSV protocols

This page describes **full profile v0.2.0**. The original strict JSONL validator/CSV utility
is for **lite schema 1**, documented in [lite-profile.md](lite-profile.md); it must not be fed
schema-2 status objects. The full dashboard uses the device's `/api/log.csv` directly.

## Shared actions

Web, TFT/keypad and serial dispatch the same portable action definitions/state machine.
Physical-output permissions cannot be changed by any runtime action.

| Action | Serial example | HTTP form fields after `action` | Preconditions |
| --- | --- | --- | --- |
| `configure` | `configure 55 11 40` | `a=IM`, `b=FM`, `c=setpoint` | Setup, valid recipe |
| `start` | `start` | none | Setup; fresh environment/scale/I/O, stable calibrated load, closed door, airflow if heat armed |
| `pause` | `pause` | none | Drying |
| `resume` | `resume` | none | Paused and ready; never automatic |
| `temperature` | `temperature 41` | `a=degrees_C` | Valid 30–50 °C setpoint, not fault |
| `continue` | `continue 10` | `a=lower_FM` | Model target reached, fresh/ready, lower FM and lower not-yet-reached mass target |
| `finish` | `finish` | none | Drying, paused or target reached; does NOT claim product is dry |
| `new_batch` | `new_batch` | none | Setup/finished; clears retained history; export first |
| `tare` | `tare` | none | Setup, stable raw samples; operator must empty cabinet |
| `calibrate` | `calibrate 1000` | `a=reference_grams` | Setup, tared, steady known-mass raw readings |
| `reset_fault` | `reset_fault` | none | Fault cause resolved, fresh/ready, chamber ≤53 °C and valid load |
| `silence` | `silence` | none | Silence alarm; does not clear a fault |

The embedded application rate-limits action attempts to one per 300 ms. Numbers must parse
as finite floats and have the exact expected arity. NaN/infinity/trailing garbage, unknown
actions, duplicate/missing/extra parameters and oversized values are rejected.

## Device HTTP routes

| Method / route | Access | Response |
| --- | --- | --- |
| GET `/` | Read-only, no token | Self-contained flash HTML/CSS/JS; no external assets |
| GET `/api/status` | Read-only | Bounded schema-2 JSON; stale/unavailable numeric readings are null |
| GET `/api/history` | Read-only | `{records:[...],damaged_records:boolean}` |
| GET `/api/log.csv` | Read-only | Attachment for current retained batch; empty unknown values |
| POST `/api/action` | Token required | `{accepted:boolean,message:string}`; 200 or rejected-state 409 |
| POST `/api/time` | Token required | Form `utc=epoch_seconds`, valid 2024–2099 UTC; optionally updates RTC |

Control headers: `X-AgriDry-Token: <32 lowercase hex boot token>` and
`Content-Type: application/x-www-form-urlencoded`. Supplied Origin must match the device's
`http://Host`. Mutating GETs return 405; invalid/missing token or cross-origin request returns
403; malformed parameters 400; unsupported content type 415. No CORS control permissions are
provided. Tokens are compared without early per-character return; this is not a security audit.

The token is printed only on the local boot console, changes on reboot and is not returned
by any device route. Read-only process data is not private. Device HTTP is **unencrypted**;
use an isolated trusted LAN/AP, not port forwarding or a public network. Physical serial and
keypad access are trusted. See [SECURITY.md](../SECURITY.md).

Example using a local shell variable, not a committed token (substitute the printed IP):

```sh
# Enter the fresh console token into this shell variable without saving it in source control.
read -r TOKEN
curl -X POST http://192.168.4.1/api/action \
  -H "X-AgriDry-Token: $TOKEN" \
  -H 'Content-Type: application/x-www-form-urlencoded' \
  --data 'action=configure&a=55&b=11&c=40'
```

## Status schema 2

Top level: `schema=2`, `project=AgriDry`, version, profile (`simulated`, `hardware`,
`desktop_demo`), state/fault/pause reason, uptime ms, active seconds, UTC/null and alarm.

- `environment`: inside/outside °C/RH, hottest chamber reading, combined freshness and
  primary/backup availability. Outside sensing remains required even if inside fallback works.
- `scale`: grams/null, connected/calibrated/stable/overload.
- `batch`: recipe, locked W0/null, dry matter/target/null, estimated moisture/progress,
  ETA/null, `eta_measured`, `eta_source` (`regression`, `initial_assumption`, `insufficient_loss`),
  continuous-target flag and **`estimate_only:true`**.
- `actuators`: compile-time permissions, requested/applied heater duty, requested/applied
  exhaust fan command, `fan2=external_unmonitored`, and the asserted airflow input.
- `safety`: closed door, fresh healthy I/O, readiness to start/resume. This is not a safety certificate.
- `storage`: eeprom/ram, record count/capacity (64), compactions, current interval seconds,
  damaged-record flag. `network`: disabled/access_point/station/desktop.

Applied output means last **commanded** signal, not heater-current, relay-position or fan-speed
measurement. A disconnected browser disables its controls and marks cached values; it cannot
change device interlocks. Browser-side gating is usability, not authorization.

## History and CSV

A JSON history row is:

```text
[active_seconds, weight_g, inside_c, outside_c, inside_rh_pct, utc_or_null, state, sensor_valid]
```

Rows are oldest-first and may be coarsened by [compaction](storage.md). Invalid rows are not
used as continuous chart segments. Chart time is **active drying time**, not wall time.

CSV columns:

```text
utc_epoch_s,active_seconds,weight_g,inside_c,outside_c,inside_rh_pct,heater_applied_pct,state,valid,assumed_initial_moisture_pct,estimated_moisture_pct
```

Moisture in CSV is recalculated from the current batch's locked dry matter and each retained
mass, with validity checks. Unknown numbers/UTC are empty. No free-text user fields are
exported as spreadsheet formulas. Retention is finite; download before new batch.

## Serial and keypad

Serial is 115200 baud, LF-terminated ASCII; `status` prints the full JSON. The parser accepts
at most 79 bytes, discards malformed/overlong input and services at most 32 bytes/loop.
Embedded command acknowledgments are compact JSON; status is also emitted every five seconds.
Boot messages/AP secrets are mixed human text, so do not parse the entire console as pure JSON.

**NodeMCU physical full mode is TX-only:** RX/GPIO3 is outdoor DHT data. Use keypad or web for
controls; disconnect DHT RX wiring while uploading. S3/native USB and simulation permit input.
Keypad mapping and human confirmations are in the [operator manual](manual/operation.md).

## Desktop-only extensions

`scripts/run_dashboard.py` serves `/styles.css` and `/app.js` separately, plus
GET `/api/demo-token` (`virtual_only:true`) and POST `/api/demo` for synthetic scenarios:
`door_open`, `overheat`, `sensor_loss`, `restore`, `advance`. These routes are **absent from
firmware**. Restore repairs synthetic readings, not latched faults; advance simulates ten
minutes through the real C++ control core. Never point end-to-end fault-injection scripts at
physical equipment. The demo is a workflow illustration, not a drying-physics model.
