# Developer utilities

All tools use Python's standard library (Python 3.9+). Run them from the repository root.

## Validate telemetry

```sh
python3 tools/validate_telemetry.py demo/sample-telemetry.jsonl
python3 tools/validate_telemetry.py - < demo/sample-telemetry.jsonl
# Add --mixed for JSON boot/ack/help/error objects in a captured firmware log.
```

Strict telemetry-only input is the default. Empty logs, malformed JSON, duplicate keys,
missing/extra fields, non-finite values, invalid types and unsafe output-state combinations
fail with a nonzero exit code and an error line number. `--mixed` skips non-telemetry **JSON
objects**, not ROM boot text or arbitrary serial noise. At least one telemetry record is required.

The shared schema/consistency rules are in [telemetry.py](telemetry.py), documented in the
[serial protocol](../docs/serial-protocol.md). No bean-moisture value is invented.

## Convert to CSV

```sh
mkdir -p demo/out
python3 tools/telemetry_to_csv.py demo/sample-telemetry.jsonl demo/out/session.csv
```

Input is validated before each row is written. Output must be a new file, different from
input, with an existing parent directory. An error removes the newly created partial CSV;
an existing CSV is never overwritten. `--mixed` follows the same policy as the validator.
Column order is stable, booleans are `True`/`False`, and JSON null becomes an empty cell.

## Export an Arduino sketch

```sh
python3 tools/export_arduino.py
```

See [arduino-ide/README.md](../arduino-ide/README.md) for dependencies, supported board-core
baselines and configuration. The exporter refuses to replace an existing folder and excludes
private/per-device `local_config.h`. It does not download libraries or compile/flash the sketch.
