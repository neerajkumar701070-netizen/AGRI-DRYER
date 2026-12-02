# Initial prototype risk register

All items are **open**. Software mitigations below are implemented design features, not
verified reductions of real installation risk. The owner must assign reviewers and record
hardware-specific evidence before any deployment.

| Hazard / failure | Starter behavior | Additional required work |
| --- | --- | --- |
| Excessive chamber heat | Latched high-temperature fault, heat off, fan requested | Independent thermal cutoff, passive thermal design, reference measurements |
| Invalid/disconnected sensors | Invalid/stale sample fault; explicit safe reset | Wiring/noise tests, calibration, redundancy, condensation testing |
| Plausible but biased sensor | Cannot reliably detect bias | Independent reference, calibration schedule, placement study |
| Fan stall or blocked airflow | Fan request only; no airflow feedback | Tachometer/airflow supervision and independent thermal protection |
| Welded relay or shorted driver | Cannot isolate load power | Appropriate isolation, fusing, physical disconnect, qualified design |
| Active-low output energizes at boot | Inactive latch before output mode only after code starts | Hardware pull/bias/interlock, boot/reset/brownout tests |
| MCU freeze or loss of power | No guaranteed software response | Independent protections, watchdog/power-loss analysis, passive safe state |
| Wet product declared dry | No completion state or moisture claim | Independent calibrated product-moisture method and crop-specific stopping criteria |
| Food contamination / uneven drying | Not assessed by firmware | Food-contact design, hygiene, loading/airflow and storage validation |
| Battery/solar electrical fault | No charging or battery management code | Suitable battery protection, charge controller and enclosure |
| Unauthorized serial access | Local interface is unauthenticated | Physical access control; threat model before adding networking |
| Configured wrong board/polarity | Basic pin/mode compile guards | Verify actual schematics, labels, memory and driver polarity without load power |

A session timeout is an abnormal-condition fault, not evidence that drying finished.
See [architecture](../docs/architecture.md) for exactly what the controller does and does not do.
