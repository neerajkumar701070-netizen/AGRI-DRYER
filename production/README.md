# Production preparation — NOT deployment approval

Full hardware adapters and workflows are implemented, but the actual dryer, power electronics
and crop process are **not commissioned** by this repository. All physical validation gates
remain open. Never operate prototype heating unattended.

- [full_config.example.h](full_config.example.h): physical full instrument adapter, fan/heater
  permissions **OFF**. Review the [full pin map](../docs/PIN-MAP.md) before copying.
- [network_secrets.example.h](network_secrets.example.h): empty station credential template;
  private live header stays ignored and is never exported.
- [local_config.example.h](local_config.example.h): **lite** two-DHT22 physical adapter only;
  not interchangeable with full settings/wiring.
- [commissioning.md](commissioning.md): staged engineering, instrumentation, recovery,
  network, driver-signal and crop-validation checklist; boxes remain intentionally open.
- [Risk register](../compliance/risk-register.md): failures software cannot reliably solve.

A green cross-build proves compilation, not GPIO levels, control-loop timing, thermal safety,
real EEPROM endurance, product moisture or food quality. Qualified independent thermal/power
protection, hardware and process review, measurement evidence and an explicit installation
release decision are mandatory before any deployment claim.
