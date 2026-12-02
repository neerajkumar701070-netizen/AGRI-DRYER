# Roadmap — not implemented yet

The present starter is a local control/sensing foundation. These are future tasks, not
features implied to exist by the “IoT” project vision.

## Before field trials

- Assign a hardware revision and review schematics, power system, thermal isolation, food
  contact, enclosure, and independent protection.
- Calibrate both air sensors; assess placement, gradients, airflow, condensation and drift.
- Establish a calibrated **product-moisture** reference and crop-specific test protocol.
- Run fault-injection, boot/reset/brownout, fan failure, and relay/driver failure testing.
- Choose an explicit project license and complete the dependency-notice review.

## Validated drying control

- Record actual batch mass, process method, loading, weather, energy, crop temperature,
  moisture samples, and measurement uncertainty.
- Compare a responsive controller with an appropriate baseline; report reproducible results
  before claiming faster drying, lower losses, energy savings, or better coffee quality.
- Design automatic stopping only after an independent moisture method is validated.
- Add distinct, tested crop profiles rather than reusing coffee settings universally.

## Optional IoT features

- Read-only local dashboard and durable time-stamped logs.
- Authenticated, encrypted telemetry with offline operation and per-device provisioning.
- Security/threat review before remote control or updates; signed/recoverable OTA if needed.
- Accessible local-language documentation and maintenance guidance for intended users.

See [ADVANCED-IDEAS.txt](../ADVANCED-IDEAS.txt) for research directions and
[production readiness](../production/README.md) for unresolved deployment gates.
