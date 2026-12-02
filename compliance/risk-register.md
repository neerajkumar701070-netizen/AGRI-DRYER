# Prototype risk register — all physical mitigations unverified

All items remain **open** until reviewers provide installation-specific evidence. Implemented
software behavior is not a quantified risk reduction, safety certification or release approval.

| Hazard / failure | Full firmware behavior | Required independent work |
| --- | --- | --- |
| Excessive chamber/solar heat | First high-limit fault, heater demand off, gated cooling request; hottest fresh chamber sensor may trip | Independent thermal cutoff, passive heat strategy, reference measurements |
| Invalid/disconnected instruments | Freshness/validity faults; SHT falls back to inside DHT; outside still required | Noise, placement, bias, condensation, redundancy/common-cause and calibration studies |
| Plausible but biased sensor | No reliable bias diagnosis | Independent instruments, drift checks, maintenance and representative sampling |
| Fan stall / blocked circulation | Airflow input required for physical heat; exhaust command not feedback | Validated proof device, stuck-input analysis, hardwired thermal/airflow isolation |
| Welded/shorted driver | Cannot guarantee interruption of load power | Correct ratings, fuses, contact isolation, physical E-stop and qualified power design |
| PCF / MCU boot enables a load | PWM initialized low and safe I/O latch after code begins | Fail-low gates/buffers, power sequencing, pulls and boot/reset/brownout measurements |
| MCU freeze / slow HTTP / stuck I²C | Stale checks on return; bounded work where practical; heat removed for storage writes | Independent hardwired cutoff and worst-case loop-latency/watchdog analysis |
| Wrong mass model / wet product | `estimate_only`, load plausibility, continuous model-target confirmation | Independent IM/final product moisture and storage-safety validation; no spillage/tare deception |
| EEPROM corruption / wear / power loss | CRC/readback, inactive-bank commit, interrupted sessions paused, visible RAM fallback | Actual electrical power-fault/endurance/retention testing and export/backup procedure |
| Clock invalid / NTP unavailable | Unknown UTC is null; active time independent | RTC/battery circuit/time validation and traceable external experiment records |
| Unauthorized local-network control | Per-boot token, POST/form/Origin checks, random AP credentials | Isolated trusted LAN, physical console protection; no TLS/security-audit guarantee |
| Exposed process records | Read-only status/history/CSV need no token | Network/data privacy review; do not expose to internet |
| Food contamination / uneven drying | Not assessed by firmware | Food-contact/hygiene/load/airflow validation, sampling and maintenance |
| Solar/battery/electrical fault | No charging or battery-management firmware | Suitable power-system design, independent protections and local requirements review |
| Wrong profile/wiring | Compile guards and distinct documented full/lite maps | Verify exact schematics, memory, pins, polarity, proof contacts and driver levels |

Timeout is a **fault**, and Finished is an **operator action**, not proof of dry/safe product.
See [architecture](../docs/architecture.md), [security](../SECURITY.md) and
[commissioning](../production/commissioning.md). The lite profile lacks weighing, airflow
inputs and persistent recovery; do not attribute full interlocks to a lite build.
