# Development scripts

Run from repository root, Python 3.9+ and C++11 compiler (`g++`, or set `CXX`).

- `python3 scripts/check.py`: strict full/lite native tests, dashboard bundle check,
  reproducible fixture, Python HTTP/tools/export tests, host-double builds, compile guards
  and repository/doc links. No downloads or physical I/O.
- `python3 scripts/run_dashboard.py --host 0.0.0.0 --port 8080`: local dashboard backed by the
  real portable C++ full core and synthetic sensors. Relative browser APIs work in a hosted
  preview. Desktop-only controls are not present on device firmware.
- `python3 scripts/run_demo.py`: deterministic lite JSONL demo.
- `common.py`: shared native build helper and source lists.

Native executables are temporary, not committed. The dashboard server is a development
server, not a secure public service or proxy to hardware. It cannot energize physical loads.
These scripts do not replace actual ESP cross-builds or installation commissioning. See
[testing](../docs/testing.md) and [demo notes](../demo/README.md).
