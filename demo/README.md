# Desktop demonstrations

All readings are synthetic. No motor/heater/serial port is opened by either desktop path.
Requires Python 3.9+ and a C++11 compiler; no Python packages, hardware or network downloads.

## Full interactive dashboard

```sh
python3 scripts/run_dashboard.py --host 0.0.0.0 --port 8080
```

Open localhost:8080 on that machine, or the supplied hosted Live Preview. Enable demo
controls, start a batch, try door/overheat/sensor scenarios, restore readings, explicitly
reset/resume, advance ten virtual minutes, continue to a lower target, finish and export.
New batch clears the process history. A fresh server is recommended for browser tests.

[full_simulator.cpp](full_simulator.cpp) is a JSON-line bridge using the **same portable
session/scale/journal/commands/status sources** as firmware. The Python HTTP server enforces
its demo token, POST/Origin/form contract and serves `web/` assets by relative URLs. It uses
a bounded accelerated mass trajectory, not validated thermal or crop physics. Virtual
applied heat and all physical permissions remain zero.

The desktop-only `/api/demo-token` and `/api/demo` routes do not exist on embedded firmware.
They intentionally permit convenient synthetic controls, so do not expose this development
server publicly or treat it as a secure proxy for actual equipment.

## Reproducible lightweight JSONL demo

```sh
python3 scripts/run_demo.py
mkdir -p demo/out
python3 scripts/run_demo.py > demo/out/simulation.jsonl
python3 tools/validate_telemetry.py demo/out/simulation.jsonl
```

[simulate.cpp](simulate.cpp) produces [sample-telemetry.jsonl](sample-telemetry.jsonl), an
exact eleven-record fixture: idle, explicit start, humidity release, thermal hysteresis,
over-temperature at boundary, good sample with fault still latched, safe reset, explicit
restart and a stale-sample fault. Logical fan requests cannot energize anything.

This is the **lite telemetry format**, not full schema-2 status. After intentional changes,
regenerate and review the fixture with `python3 scripts/run_demo.py > demo/sample-telemetry.jsonl`,
then run `python3 scripts/check.py`. No screenshot or fixture here is a real drying curve,
product-moisture measurement or evidence of process quality.
