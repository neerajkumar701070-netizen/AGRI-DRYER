# Optional browser smoke test

**Fresh desktop demo only. Never target physical equipment.** The test checks the
`desktop_demo` profile before issuing any action. All sensor faults and time advances are
synthetic and physical output permission is always zero.

Requires Node 22.17+, the pinned npm dependencies and a compatible Linux browser runtime.
The bundled serverless Chromium still needs shared NSS/NSPR libraries on ordinary Linux.
Alternatively set `CHROMIUM_EXECUTABLE` to an installed compatible Chromium/Chrome binary.
On other desktop platforms, use that platform's installed executable rather than the Linux
serverless binary. No browser download is needed by the actual firmware/dashboard.

```sh
# Terminal 1, repository root:
python3 scripts/run_dashboard.py --host 0.0.0.0 --port 8080
# Terminal 2:
npm ci --prefix tests/browser
npm test --prefix tests/browser
```

`AGRIDRY_DEMO_URL` overrides the test URL (default http://127.0.0.1:8080). Browser-facing
application code uses relative URLs; the loopback default is only for this same-machine
test runner. Do not expose the development server publicly.

The test exercises read-only/token gating, recipe, start/pause/resume, door pause,
over-temperature/sensor-loss latching, explicit reset, model-target/continue/finish/new,
CSV, offline disabled controls and no remote requests. Viewports: 1440, 768, 390 and 320 px.
Screenshots are written under ignored `.cache/screenshots/`, not automatically added to Git.
README media must be deliberately selected and clearly labeled synthetic.

These are UI/workflow tests, not an accessibility audit, penetration test, real sensor/driver
test or food-safety validation. HTTP security rules are separately tested by the standard
Python suite against the portable C++ simulator. Physical commissioning remains open.
