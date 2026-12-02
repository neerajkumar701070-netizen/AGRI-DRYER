# AgriDry operator manual

**Version 0.2 · research prototype · full profile**

Operate only a reviewed, supervised prototype. A browser command is not an emergency stop.
Use the physical power disconnect and independent protection specified for your installation.
No crop/process, electrical or food-safety approval is implied by this manual.

1. [Quick start and first connection](quick-start.md)
2. [Empty tare and known-mass calibration](calibration.md)
3. [Session workflow, dashboard and keypad](operation.md)
4. [Faults and troubleshooting](troubleshooting.md)

## Before every batch

- Confirm the correct firmware/profile, calibrated instruments, empty tray tare and stable load.
- Inspect the chamber, tray contact, wiring, ventilation, cleaning and product loading.
- Verify the door switch and airflow proof; do not bridge them to force readiness.
- Independently establish initial moisture and appropriate crop/process limits. The example
  55%→11% /40 °C recipe is **not** a validated recommendation.
- Verify independent thermal/power protection and emergency isolation before any heater use.
- Check time/storage indicators; RAM-only logs vanish on loss of power.

## What the numbers mean

**Air RH ≠ bean moisture.** Estimated moisture and model target use a constant-solids mass
balance based on the initial moisture and locked starting mass. Spilled/removed product,
scale drift, tray contact or wrong IM can look like water loss. Validate actual crop moisture
and storage suitability independently; never tare/recalibrate a batch to force completion.

**Applied heater/fan means commanded output**, not measured current, contact position, fan
speed or effective airflow. Fan 2 is externally powered and unmonitored. A proof switch can
fail or be miswired. Software cannot detect all hazardous failures.

**Finished is an operator decision**, not a “dry and safe” certificate. A timeout is a fault.
Download the retained CSV before new batch; compaction thins old samples/transitions.

For engineering setup see [configuration](../configuration.md), [pin map](../PIN-MAP.md),
[parameters](../PARAMETERS.md) and [commissioning](../../production/commissioning.md).
