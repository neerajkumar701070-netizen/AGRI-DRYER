# Testing and evidence boundaries

## Dependency-free native and integration checks

Requires Python 3.9+ and C++11 (`g++`, or set `CXX`). From repository root:

```sh
python3 scripts/check.py
```

The suite covers:

- **23 lightweight C++ tests:** state/faults, hysteresis, freshness/rollover, output requests,
  invalid limits and bounded/null-safe telemetry.
- **31 full C++ tests:** mass model, recipe validation, interlocks/PI, continuous target,
  door/pause/resume/continue, load changes, faults/reset/no-rise/timeout, rolling regression,
  power recovery, scale/calibration, CRC codecs, bounded status/CSV, journal recovery and
  interval-doubling compaction. The compaction test cuts modeled writes at **every byte
  boundary** across inactive-bank copy, header commit, append and second commit.
- Python tests for full-core HTTP/demo contracts, token/method/Origin/form checks, finite
  numeric parsing/arity, faults/target/CSV/new batch, time range and static-path handling.
- Python tools/export, private-header exclusion, local Markdown links and requested layout.
- Lightweight Arduino adapter **host doubles** across both board macro profiles and modes;
  full/lite compile guards; a deterministic eleven-record lightweight fixture.
- Exact generated dashboard/source match (`tools/embed_dashboard.py --check`).

Host doubles and byte-failure injection are **not physical ESP/EEPROM tests**. The full
Arduino driver layer is cross-compiled separately, not validated by synthetic HTTP tests.
The current test count is printed by each suite; add tests with behavior changes rather
than treating counts as a correctness guarantee.

Optional sanitizer build (no hardware):

```sh
g++ -std=c++11 -Wall -Wextra -Werror -pedantic \
  -fsanitize=undefined -fno-sanitize-recover=all -g \
  -I src/agridry -I src/agridry/full tests/full_test.cpp \
  src/agridry/full/{session,scale,journal,commands,status}.cpp \
  src/agridry/controller.cpp -o /tmp/agridry-full-ubsan
/tmp/agridry-full-ubsan
```

## Actual ESP toolchains

```sh
python -m pip install -r requirements-dev.txt
pio run -e esp8266-full
pio run -e esp32s3-full
pio run -e esp8266
pio run -e esp32s3
```

CI in [ci.yml](../.github/workflows/ci.yml) compiles **eight configurations**:
both boards × full/lite × synthetic/disarmed physical instruments. Hardware jobs copy the
matching reviewed example; no job enables heater/fan permission or flashes a board.
A real cross-build checks platform headers, driver APIs and linkage, not physical correctness.

PlatformIO needs downloads from its registries/toolchain hosts beyond GitHub/PyPI. Restricted
networks may block local downloads. Never report host-only tests as successful ESP builds;
inspect the exact commit's Actions checks. A workflow definition alone is not a passing run.

## Browser checks (optional development dependencies)

Requires Node 22.17+ and a compatible Linux Chromium runtime (including NSS/NSPR shared
libraries), or an installed browser via `CHROMIUM_EXECUTABLE`. These dependencies are
**test-only**; none are served by the dashboard or included in firmware.

Terminal 1:

```sh
python3 scripts/run_dashboard.py --host 0.0.0.0 --port 8080
```

Terminal 2:

```sh
npm ci --prefix tests/browser
npm test --prefix tests/browser
```

Run against a **fresh virtual server only**, never a physical device. The test refuses a
non-desktop profile. It exercises token/read-only gating, recipe/start/pause/resume,
door/overheat/sensor faults, explicit reset, target/continue/finish/new batch, CSV, disconnected
control disabling, no external requests and desktop/768/390/320 px layouts. Screenshots go
under ignored `.cache/screenshots/`; the README image is a deliberately selected labeled
synthetic rendering, not a hardware result. See [browser test notes](../tests/browser/README.md).

## Commissioning remains mandatory

No physical hardware flashing, measurement, thermal cutoff test, actuator/airflow verification,
real EEPROM endurance/power-cut test, crop trial, food-safety test or regulatory certification
is established by this repository. Complete
[commissioning](../production/commissioning.md) with load power initially isolated. Record
hardware revision, firmware commit/profile/config, calibration, uncertainty, timing, faults,
operator/reviewer and raw evidence. All installation checklist boxes intentionally remain open.
