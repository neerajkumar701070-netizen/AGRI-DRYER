# Commissioning checklist

**No checks are complete yet.** Record test evidence, reviewer, date, hardware revision,
firmware commit, configuration, instruments and calibration for the actual installation.
Keep load power disconnected until the relevant engineering review is complete.

## 1. Design review, before energizing anything

- [ ] Confirm exact ESP module/carrier, GPIO routing, USB mode, flash/PSRAM, and sensor models.
- [ ] Have qualified personnel review the power/driver design, ratings, fusing, grounding,
      enclosure, isolation, inductive suppression, and solar/battery protections.
- [ ] Provide a suitable independent thermal cutoff/limiter and physical emergency isolation.
- [ ] Assess passive cooling, solar heat that cannot be switched off, fan power loss and stalls.
- [ ] Review food-contact materials, cleaning, condensation and applicable local requirements.

## 2. USB/sensor-only tests, actuators physically unpowered

- [ ] Run `python3 scripts/check.py` and compile the correct real ESP target.
- [ ] Inspect the local header and verify simulated versus hardware mode in telemetry.
- [ ] Keep both actuator permission switches at zero; confirm no output commands are enabled.
- [ ] Compare chamber/ambient readings with suitable calibrated reference instruments.
- [ ] Check representative placement, temperature/RH gradients, noise and response lag.
- [ ] Confirm start is rejected before the first valid sample.
- [ ] Disconnect each sensor in turn; confirm latched fault and heat-off requests.
- [ ] Reconnect/cool sensors; confirm recovery requires explicit `reset`, then explicit `start`.
- [ ] Confirm a run-time limit faults, never announces drying completion.

## 3. Driver-signal tests, still without load power

- [ ] Verify GPIO numbers and active-high/active-low driver polarity electrically.
- [ ] Use a safe indicator/test load and enable only the reviewed fan logic first.
- [ ] Measure inactive and active levels, boot/reset/upload, USB reconnect, brownout and MCU
      unpowered behavior; add hardware bias/interlocks where needed.
- [ ] Confirm configured but disabled heater input stays inactive after initialization.
- [ ] Inject reviewed fault conditions safely; verify the heater-off/fan-on logical response.
- [ ] Validate independent protections for a failed MCU/driver; a serial command is not an E-stop.

## 4. Qualified, supervised integration testing

- [ ] Independently verify all thermal cutoffs and physical isolation before testing any heater.
- [ ] Assess stalled/blocked fan, power loss, sensor bias/condensation, stuck/welded driver,
      watchdog behavior and recovery without creating an uncontrolled heat source.
- [ ] Measure actual airflow and thermal behavior under worst expected solar/weather conditions.
- [ ] Verify the design does not rely on software to interrupt hazardous power.

## 5. Crop/process validation and release decision

- [ ] Establish an independent, calibrated product-moisture method and sampling plan.
- [ ] Validate crop-specific temperature/airflow/loading limits and final storage requirements.
- [ ] Record uncertainty, repeatability, batch uniformity, contamination and product quality.
- [ ] Do not use chamber RH or a six-hour timer as proof of 11.5% bean moisture.
- [ ] Complete the risk/regulatory/licensing review, operating instructions and maintenance plan.
- [ ] Obtain an explicit documented release decision for a specific installation; no such decision
      is made by this repository or by its automated tests.
