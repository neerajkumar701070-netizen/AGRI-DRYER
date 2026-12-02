# Development scripts

Run from the repository root with Python 3.9+ and a C++11 compiler:

```sh
python3 scripts/check.py
python3 scripts/run_demo.py
```

- `check.py`: strict native control tests, deterministic demo comparison, Python utility
  tests, host-double firmware integration checks, unsafe-configuration compile checks,
  screenshot-layout and local Markdown-link checks.
- `run_demo.py`: compile/run the shared control core against synthetic inputs; output is JSONL.
- `common.py`: shared compiler helper. Set `CXX=clang++` to choose a different C++ compiler.

Executables are created in temporary directories and removed automatically. No network access
is required. These scripts do **not** replace real ESP compilation or bench testing. See
[testing.md](../docs/testing.md) for the separate PlatformIO and hardware validation paths.
