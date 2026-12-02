# Roadmap — separate from implemented software

Full batch control, an offline-asset local dashboard, weighing, rolling-regression ETA,
TFT/keypad and recoverable compacted history are now implemented. The following items are
**not completed** and must not be inferred from a nice UI or successful compilation.

## Before any field trial

- Assign an exact hardware revision and review power/thermal/electrical/food-contact design.
- Provide independently validated thermal/door/airflow isolation and physical emergency cutoff.
- Measure actual GPIO/PCF boot, reset, brownout, output polarity and worst-case loop latency.
- Calibrate air instruments/scale and test noise, gradients, condensation, bias and drift.
- Verify real EEPROM power-fail/endurance behavior and recovery with all actuator power isolated.
- Establish independent initial/final product-moisture and storage-safety sampling methods.
- Complete risk/regulatory review, operator training and maintenance; choose a project license.

## Evidence-led control improvements

- Record traceable crop mass, process method, loading, weather, energy, crop temperature,
  independent moisture samples, uncertainty and all failed experiments.
- Validate the constant-solids model and regression errors across conditions; compare with
  suitable baseline drying. No faster-drying, quality or energy claim is established yet.
- Consider dedicated product-moisture/water-activity and heater-current/fan-speed measurements.
- Validate separate crop profiles; never reuse the reference incense recipe for coffee.
- Improve retention/wear strategy and multi-batch archives after the actual logging needs are known.

## Optional connectivity and usability

- Threat-model encrypted telemetry/provisioning and credential lifecycle before cloud/MQTT.
- Signed/recoverable OTA only after secure key management and recovery design.
- Accessibility audits, larger-text/high-contrast options, local-language manuals and calibration
  history. The current responsive dashboard is not an accessibility certification.

See [advanced ideas](../ADVANCED-IDEAS.txt), [implemented specification](../docs/SPEC-USER-DOCUMENTATION.md)
and [open production gates](../production/README.md).
