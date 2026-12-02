# Testing

## Offline, no hardware or third-party Python packages

Requires Python 3.9+ and a C++11 compiler. From the repository root:

```sh
python3 scripts/check.py
# Optional alternative compiler:
CXX=clang++ python3 scripts/check.py
```

This command:

1. Compiles the portable control/telemetry tests with strict warnings treated as errors.
2. Exercises start/stop/reset, ventilation/heat hysteresis, invalid and stale sensors,
   over-temperature, maximum session duration, first-fault latching, rollover, invalid
   settings, and bounded/non-finite-safe JSON serialization.
3. Compiles/runs the deterministic demo and compares it with the checked-in fixture.
4. Runs Python tests for telemetry schema, CLI behavior, CSV overwrite/error handling,
   Arduino exports, local documentation links, and the screenshot's directory layout.
5. Builds/runs the firmware adapter using **host doubles**, for both board macro profiles,
   with simulation, real-sensor/disarmed, active-high, and active-low configurations.
6. Confirms unsafe mode/pin combinations fail compilation. Adapter checks include safe
   initialization, command overflow/NUL handling, serial work limits, and stale checks
   before replacement samples.

Host doubles are **not actual ESP builds** and cannot validate drivers, USB timing, board
routing, boot pin states, watchdog behavior, power electronics, or sensor accuracy.

## Actual ESP toolchains

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements-dev.txt
pio run -e esp8266
pio run -e esp32s3
```

The [GitHub Actions workflow](../.github/workflows/ci.yml) runs offline checks and compiles
both ESP boards in two modes: simulated and real DHT22 sensors. The latter copies the
example local config, which keeps all actuators disabled. CI never flashes hardware.

A PlatformIO build needs downloads from its platform/package registries in addition to GitHub
and PyPI. A restricted network can block these downloads; in that case an offline test pass
must **not** be reported as a successful ESP toolchain build. Inspect the actual Actions run
and build logs. A defined workflow is not evidence of a green run.

## Manual testing before hardware deployment

Follow [commissioning.md](../production/commissioning.md), initially with actuator power
physically disconnected. Observe start rejection before sensors are ready, valid sensing,
invalid/disconnected sensors, latched faults, explicit reset, output polarity, boot/reset,
brownout behavior, and independent thermal protection. Verify real temperatures with a
reference instrument and real product moisture with an appropriate independent method.

None of these software tests establishes food safety, final bean moisture, hardware safety,
regulatory compliance, or production readiness. Record exact hardware revisions, firmware
commit, configuration, calibration, test conditions, and failures before making claims.
