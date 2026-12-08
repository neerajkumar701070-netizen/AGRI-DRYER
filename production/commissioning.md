# Commissioning checklist — all installation checks open

**No physical checks are complete.** Record reviewer, date, hardware revision, firmware
commit/profile, private configuration revision, calibration, conditions, raw evidence and
failures. Passing host tests/CI/browser checks must not tick a hardware checklist box.
Keep all load power isolated until the relevant qualified review is complete.

## 1 · Design and independent protection

- [ ] Confirm exact ESP module/carrier, memory/USB mode, actual pin routing and selected profile.
- [ ] Review power conversion, solar/charge/battery protection, enclosure, grounds/isolation,
      load/current/thermal ratings, fuses, inductive suppression and conductor sizing.
- [ ] Fit and independently verify thermal limiter/cutoff, physical door/airflow isolation and
      a real emergency power disconnect. Browser/serial commands are not an E-stop.
- [ ] Assess passive solar heat, fan power loss/stall, blocked ducts and stuck/welded drivers.
- [ ] Review food-contact materials, cleaning, condensation, gradients and applicable local rules.

## 2 · USB/instrument-only checks — motors/heater unpowered

- [ ] Run offline checks and actual build for the correct full or lite target/commit.
- [ ] Verify real-instrument local config and both actuator permissions **zero** in status.
- [ ] Full: verify GPIO map, 3.3 V levels, I²C addresses/combined pull-ups, PCF buffer polarity,
      HX711 mechanics, TFT write-only SPI, RTC battery circuit and genuine AT24C32 behavior.
- [ ] NodeMCU full: verify GPIO0/2/15 reset levels, RX/DHT isolation during upload, TX-only console,
      reviewed hardware isolation of external USB-UART TX from GPIO3 during DHT use,
      dedicated always-selected TFT and no MISO on heater GPIO12. Acknowledge only after review.
- [ ] Compare chamber primary, backup and outdoor instruments against calibrated references;
      test primary failure/fallback, outside failure, bias, condensation and disconnected data.
- [ ] Tare EMPTY cabinet; calibrate known masses; verify zero/range/repeatability/thermal drift
      and calibration retention after reboot. Never tare an active or loaded batch.
- [ ] Verify start rejection before fresh/stable/calibrated load and with door/I/O not ready.
- [ ] Open door and break input wire; verify immediate sampled inhibit/pause and no auto-resume.
- [ ] Verify airflow proof only asserts with actual circulation; test open/broken/stuck contacts.
- [ ] Inject reviewed safe sensor/stale/I/O/scale/overload/hot-backup conditions; verify latching,
      first fault, heat-off demand, safe reset to paused and separate explicit resume.
- [ ] Verify max-duration/no-rise faults and continuous target confirmation without live heat.

## 3 · Storage, clock and local-network resilience

- [ ] Verify valid UTC, lost-power RTC indication, NTP/manual update and unknown-time reporting.
- [ ] Verify real EEPROM CRC/readback, full-bank compaction, interval doubling, CSV/history and
      metadata clear using a safe power-fault test arrangement; record recovered/lost records.
- [ ] Interrupt power in each session state: never automatic heating, new live samples required.
- [ ] Disconnect EEPROM; confirm visible RAM-only behavior and no promised retention.
- [ ] Check actual wear/lifetime budget, not only byte-protocol tests.
- [ ] Verify AP/station reconnect, rotated boot credentials/token, forbidden GET/missing-token/
      cross-origin controls, UI disconnected gating and no demo-control endpoints on firmware.
- [ ] Protect physical console/token access; keep unencrypted HTTP on a trusted isolated network.

## 4 · Driver-signal tests — still no load power

- [ ] Measure inactive/active levels and polarity for PWM, both enable stages and buzzer.
- [ ] Verify PCF power-up released-HIGH behavior cannot energize hazardous loads; validate
      external fail-low gates/biases with MCU/driver supplies in all relevant sequences.
- [ ] Measure boot/reset/upload, USB reconnect, watchdog, brownout and MCU-unpowered behavior.
- [ ] Test maximum loop latency under slow HTTP clients, TFT, I²C faults, serial flooding,
      flash writes/EEPROM compaction and low supply; verify independent isolation during hangs.
- [ ] Enable only the reviewed fan path first with a safe indicator/test load. Heater permission
      remains zero until the independent protections and signal evidence are accepted.

## 5 · Qualified supervised integration and crop validation

- [ ] Independently test thermal/door/airflow/emergency isolation before any heater test.
- [ ] Safely assess fan stall/blocked airflow, shorted driver, sensor bias and stuck MCU; firmware
      must not be the sole interruption of hazardous power. Never create uncontrolled heat.
- [ ] Measure airflow and worst-case thermal behavior across expected weather/loading conditions.
- [ ] Establish traceable initial/final product-moisture method, wet basis, sampling uncertainty,
      batch uniformity, time/temperature/airflow limits and storage requirements.
- [ ] Validate cleanliness, crop quality and outcomes against appropriate independent baselines.
      Model target, chamber RH, ETA, timeout or Finished are never proof of safe product.
- [ ] Complete risk/regulatory/licensing, operator training, maintenance and failure-response plans.
- [ ] Obtain a documented release decision for a specific installation. No such decision is made
      by this repository, assistant, test suite, screenshot or directory named production.
