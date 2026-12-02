# Developer tools

Python 3.9+ standard library only. Run from repository root.

## Dashboard assets → firmware flash

```sh
python3 tools/embed_dashboard.py
python3 tools/embed_dashboard.py --check
```

Edit maintained `web/index.html`, `styles.css` and `app.js`. The deterministic bundler inlines
only those local assets into `src/agridry/full/dashboard.h`, stored in flash/PROGMEM.
`--check` fails on drift. No CDN, remote font, build service or node package is required for
firmware assets. Node packages under tests/browser are optional **test-only** dependencies.

## Full/lite Arduino export

```sh
python3 tools/export_arduino.py
python3 tools/export_arduino.py --profile lite --output arduino-ide/export/AGRI_DRYER_LITE
```

New folder only; rejects invalid sketch names and refuses overwrites. Generates one entry
wrapper and a profile selection shared by nested translation units; copies maintained
sources/notices but omits private device/credential headers. Exports start simulated and
disarmed. It does not install libraries, compile or flash. See
[Arduino IDE instructions](../arduino-ide/README.md).

## Lite JSONL validation / CSV conversion

```sh
python3 tools/validate_telemetry.py demo/sample-telemetry.jsonl
python3 tools/validate_telemetry.py - < demo/sample-telemetry.jsonl
mkdir -p demo/out
python3 tools/telemetry_to_csv.py demo/sample-telemetry.jsonl demo/out/session.csv
```

These utilities handle **lite telemetry only**, not full schema-2 API status. Full dashboard
CSV is `/api/log.csv`; see [protocol](../docs/serial-protocol.md).

Validator rejects empty/malformed input, duplicate/missing/extra keys, invalid types/ranges,
non-finite values and unsafe output combinations. `--mixed` skips other valid JSON objects,
not ROM boot text. The converter refuses existing outputs or the input path, removes a newly
created partial output on error, uses stable field order, empty nulls and True/False booleans.
No tool fabricates measured bean moisture or safe-storage approval.
