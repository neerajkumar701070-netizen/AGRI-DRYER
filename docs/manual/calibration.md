# HX711 calibration and instrument care

**Load power physically disconnected. Empty cabinet. Setup state only.**
Use a load cell, amplifier supply and tray mechanics suitable for the actual operating range.
The software's 50 kg ceiling does not certify your scale's capacity or accuracy.

## 1 · Inspect mechanics and raw sensing

- Verify no tray/product contact with walls, cables or hoses; avoid vibration and drafts.
- Check 3.3 V-safe HX711 data levels, DOUT/SCK pin map and stable reference power.
- Let mechanics/electronics stabilize. Compare repeated unloaded raw readings.
- An HX711 at 24-bit saturation, disconnected DOUT or unstable signal must be repaired,
  not corrected by changing the calibration factor or forcing the stability flag.

## 2 · Tare the empty cabinet

In the dashboard, choose **Tare empty scale** and confirm the cabinet is empty. On keypad
in setup, press `*`, then `#` to confirm (`C` cancels). Eight raw samples are required; large
raw spread rejects the action. No already-drying batch may be tared.

Tare saves the raw zero and retains any prior valid slope. It clears the filter, so wait
for a new set of readings. On a new device, displayed grams remain unavailable until known-mass
calibration succeeds; this is not necessarily a disconnected HX711.

## 3 · Known-mass reference

Place an independently checked reference mass, enter its **grams** and select **Calibrate**.
On keypad in setup, `#` enters reference-mass entry; digits enter grams, `*` decimal,
`D` backspace, `#` confirms, `C` cancels. Use a meaningful fraction of the intended scale
range. Accepted reference range is 1–50,000 g; raw delta and spread are checked.

The slope may be negative depending on load-cell orientation. Do not change wiring merely
to force a positive number if the signed calibration works correctly. Remove/reapply the
reference and verify positive grams, empty zero, repeatability and several reference masses.

## 4 · Reboot and thermal checks

Calibration is stored with CRC in internal flash/emulated EEPROM. The external AT24C32 is
for sessions/history, not the calibration slope. A failed flash commit is reported; do not
assume a RAM-only update survives reboot. Reboot with load power still isolated and repeat
zero/reference checks, including after representative thermal soak and fan vibration.

Record firmware/configuration, reference masses and traceability, zero drift, repeatability,
uncertainty and reviewer. Calibrate air instruments and independently validate initial/final
product moisture as well; scale calibration alone does not validate the moisture model.

The simulation starts pre-calibrated at a synthetic 1,000 g; its physical calibration controls
are disabled in the dashboard. Synthetic values are not calibration evidence.
