# Security boundaries

AgriDry is a research prototype for a **trusted isolated local network**. The embedded
HTTP server is not encrypted, hardened or independently security-audited. Do not expose it
through router port forwarding, an internet-facing reverse proxy or a shared/untrusted Wi-Fi.

## Implemented boundaries

- Clean builds use synthetic sensors and disarmed fan/heater permissions. The browser cannot
  arm physical outputs or change pin mappings.
- Device control needs POST, bounded form arguments and a fresh per-boot 128-bit hexadecimal
  token printed only on the local console. Supplied Origin must match the device host.
- AP name/password are generated per boot; there is no shared default credential. Optional
  station secrets and local hardware headers are Git-ignored and excluded from exports.
- No cloud credential, persistent browser token, OTA updater, MQTT broker or remote asset
  dependency is included. Status/history/CSV are **readable without authentication**.
- Keypad and serial are trusted physical-access paths. Anyone with console access can read
  the boot token; controlling physical access is the installer's responsibility.

HTTP tokens can be observed by a capable local attacker. Read-only data is not private.
MCU web libraries can block or exhaust resources; software cannot guarantee heat interruption
while hung. Authorization is not a replacement for physical thermal/door/airflow isolation,
fusing, a qualified power design or an emergency disconnect.

## Desktop demo is not a device gateway

`scripts/run_dashboard.py` only controls a local C++ simulator. Its explicitly desktop-only
`/api/demo-token` and `/api/demo` routes are **absent from firmware**. They intentionally
support convenient synthetic controls. Never reuse the demo server as an authenticated
public proxy to actual equipment or point fault-injection browser scripts at a live dryer.

## Reporting and handling

Do not post Wi-Fi credentials, boot tokens, live private headers, private logs or unsafe
exploit demonstrations in public issues/PRs. Rotate any credentials previously pasted or
committed. If GitHub private vulnerability reporting is enabled for this repository, use it
for sensitive reports; otherwise ask the owner for a private reporting channel without
publishing exploit details. No private channel or response SLA is assumed here.

Include sanitized board/profile/commit, relevant dependency versions, reproduction using the
**virtual demo or isolated test hardware**, impact and proposed mitigation. Never reproduce a
security issue with powered hazardous loads. [Commissioning](production/commissioning.md)
and [risk register](compliance/risk-register.md) remain required regardless of test results.
