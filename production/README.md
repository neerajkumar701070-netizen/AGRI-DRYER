# Production preparation — NOT production ready

This directory contains preparation material, **not deployment approval**. The firmware is a
starter and has not been validated on the user's actual dryer, crop, or power electronics.

- [local_config.example.h](local_config.example.h) enables real sensors and explicitly keeps
  fan/heater actuation disabled. Copy it only after reviewing [hardware](../docs/hardware.md).
- [commissioning.md](commissioning.md) lists staged bench/installation checks. All checkboxes
  are intentionally open; do not tick them based only on passing software tests.
- [Risk register](../compliance/risk-register.md) tracks failures that firmware alone cannot solve.

Required gates include a qualified hardware review, independent thermal protection, real
sensor calibration, correct driver/boot behavior, airflow supervision strategy, crop-specific
moisture/process validation, electrical/food-contact/regulatory review, and maintenance plans.

No firmware build, demo, CI result, README, or folder named “production” certifies a safe
installation. Never operate a prototype heater or food process unattended.
