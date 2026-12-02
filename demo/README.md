# Desktop demonstration

Run from the repository root:

```sh
python3 scripts/run_demo.py
# Optionally save a NEW log under the ignored output directory:
mkdir -p demo/out
python3 scripts/run_demo.py > demo/out/simulation.jsonl
python3 tools/validate_telemetry.py demo/out/simulation.jsonl
```

Requires Python 3.9+ and a C++11 compiler; no boards, PlatformIO, Python packages, or network
access are needed. Set `CXX=clang++` to use another compiler. The executable is built in a
temporary directory and cleaned up automatically.

[simulate.cpp](simulate.cpp) uses the same controller and telemetry formatter as the firmware.
[sample-telemetry.jsonl](sample-telemetry.jsonl) is its deterministic 11-record output:

| Record | Demonstrated behavior |
| --- | --- |
| 1 | Idle, no sample yet, all physical output commands false |
| 2 | Explicit start; humid chamber and drier outside air request ventilation |
| 3 | Humidity ventilation releases at the lower RH threshold |
| 4–6 | Temperature fan hysteresis: on, held in the band, then off |
| 7 | Over-temperature fault at the example limit |
| 8 | A new valid/cool sample does not automatically clear the fault |
| 9 | Explicit reset returns to idle |
| 10 | Explicit restart, not automatic resumption |
| 11 | Stale data produces another latched fault |

The data is **synthetic**. It is not a drying-physics model, field measurement, moisture curve,
or claim of product quality. `sensor_mode` is always `simulated` and `outputs_enabled` always
false. A logical fan request in this log cannot energize a physical fan.

After intentional controller changes, regenerate the fixture and review the diff:

```sh
python3 scripts/run_demo.py > demo/sample-telemetry.jsonl
python3 scripts/check.py
```
