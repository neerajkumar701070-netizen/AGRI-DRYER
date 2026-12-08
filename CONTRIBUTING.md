# Contributing and review

The owner has not yet chosen an open-source project license. Read [LICENSE](LICENSE) before
assuming reuse/contribution rights; dependencies/reference material keep their own notices.
Ask the owner about contribution terms before submitting material with licensing constraints.

## Development

1. Select full or lite deliberately; never mix pin maps or private configuration headers.
2. Keep changes in maintained sources, not generated Arduino exports or dashboard bundles.
3. For UI edits: `python3 tools/embed_dashboard.py`.
4. Run `python3 scripts/check.py`; use [browser tests](tests/browser/README.md) for UI changes.
5. Compile the exact ESP profiles. CI covers both boards × full/lite × simulation/disarmed
   hardware, but does not flash a board or verify actual hardware.

## Safety-sensitive changes

Add behavior-focused tests for state transitions, target confirmation, rollover/freshness,
fault reset/recovery, output gating, bounded parsing and persistence commit order. Explain
failure modes and evidence boundaries. Do not relax limits or bypass door/airflow/calibration
checks to hide a commissioning problem. Software tests cannot close physical safety gates.

Update the manual, parameters, maps, diagrams and risk register when a contract changes.
Document data as synthetic unless it comes from a traceable real experiment. Never claim a
model target or Finished means measured bean moisture, product safety or certified equipment.
Keep unrelated changes out of a safety review.

## Secrets and generated artifacts

Do not commit live Wi-Fi credentials, tokens, device headers, `.env`, private logs, toolchain
caches, node_modules or generated binaries. Use the provided empty/disarmed templates.
Screenshots must be labeled and must not display real control tokens. The dashboard has no
runtime framework/CDN dependency; browser packages are test-only.

A useful PR describes the problem, affected profile/board, state/pin/storage/API changes,
commands/results, known gaps and whether **any** physical test was actually performed.
All installation commissioning boxes remain open without hardware-specific evidence.
