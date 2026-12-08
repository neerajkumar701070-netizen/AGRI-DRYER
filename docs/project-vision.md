# AgriDry project vision

AgriDry explores affordable solar-assisted agricultural drying: better observation of chamber,
weather and batch conditions, more deliberate local controls and less dependence on fixed
hours or weather guesses. Benefits such as reduced loss, energy savings or better crop quality
remain hypotheses until measured against appropriate baselines.

## Coffee as the initial research application

The original concept proposed freshly harvested, unroasted coffee and a final region near
10–12% moisture (wet basis), including an approximately 11.5% research goal. The full code's
55%→11% /40 °C defaults are **numeric demonstration settings**, not a validated coffee recipe.
Appropriate temperature, final moisture, water activity and safe storage depend on actual
product/process, measurement method, climate and applicable requirements.

The full implementation adds calibrated **mass** tracking to **air** sensing. Its
constant-solids triangle estimates product moisture from independently measured initial
moisture and locked starting mass. This is more explicit than inferring moisture from air RH,
but still cannot certify bean moisture, uniformity, pathogen control or safe storage.
Spillage, wrong IM, tray contact and drift all invalidate the estimate. Independent product
sampling/calibrated reference measurements remain mandatory.

## Implemented foundation versus future evidence

Implemented full features include local Wi-Fi/offline dashboard, session workflows, PI/fan
demands, weighing, TFT/keypad, UTC and recoverable compacted history. The small serial-only
starter remains as the lite profile. See [specification](SPEC-USER-DOCUMENTATION.md).

Cloud telemetry, OTA, secure remote provisioning, multi-crop recipes, crop-validated drying
models and real deployment evidence remain future work. Accessibility/local-language training,
maintenance, physical safety and measured uncertainty are as important as adding software.
The goal is useful instrumentation for farmers, not automated performance or production claims.
See [roadmap](../future/README.md) and [commissioning](../production/commissioning.md).
