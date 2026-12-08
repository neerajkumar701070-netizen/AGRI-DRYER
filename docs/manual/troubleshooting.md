# Faults and troubleshooting

**Keep load power isolated while diagnosing. Never bridge door/airflow switches, force GPIOs,
raise limits or falsify calibration to make an alarm disappear.** Use physical emergency
isolation whenever there is heat, smoke, unexpected motion or uncertain control.

| Symptom / code | What to check |
| --- | --- |
| Start disabled / not ready | Page token and connection; setup state; fresh instruments; stable calibrated ≥50 g load; closed door and healthy I/O; airflow if heat armed |
| Scale connected, grams unavailable | First tare/reference calibration incomplete, saturated raw signal or filter settling; grams are not fabricated before calibration |
| `environment_sensor` | Both chamber sources invalid or outdoor DHT invalid; inspect power/data, placement and reference instrument |
| `stale_environment` | No timely valid environment update; assess blocked loop, bus/library timing and sensor disconnection |
| `scale_invalid` / `stale_scale` | HX711 wiring, raw saturation, calibration, DOUT readiness, sampling and loop stalls |
| `overload` | Remove load safely and inspect scale capacity/mechanics; software ceiling is not a rating |
| `load_changed` | Spillage/removal, tray contact, drift, wrong IM or added load; the water-only model is invalid; do not tare to conceal it |
| `io_unavailable` | PCF2 address/power/bus, 3.3 V levels, timeout, damaged wires; read failure inhibits heat when observed |
| `airflow_lost` | Permanent circulation fan, physical proof switch and wiring; a commanded exhaust fan does not prove airflow |
| `over_temperature` | Any chamber instrument ≥55 °C; inspect heater/solar gain, sensor comparison and independent limiter; reset needs ≤53 °C |
| `no_temperature_rise` | High physically permitted duty without required rise; isolate heater and have power/sensor/airflow design reviewed |
| `run_timeout` | 24 active hours reached; abnormal condition, not drying completion; inspect process and finish deliberately after safe reset |
| `configuration` | Invalid compile-time/session limits; correct reviewed build, not repeated resets |
| Door closed but session paused | Expected: close is debounced and never auto-resumes; inspect then explicitly Resume |
| Reset rejected | Fault cause still present, too hot, unstable/invalid load or interlocks not ready; keep safe and resolve cause |
| AP missing / station fails | Read new boot credentials, allow 30 s fallback, check station header locally; browser must join correct network |
| Control token rejected | Reboot changed token, wrong case/length or wrong device; read local console, never publish it |
| NodeMCU ignores serial commands | Physical full mode is TX-only because outdoor DHT uses RX; use web/keypad; disconnect RX sensor during upload |
| RX/outdoor DHT fails or bus contention | Isolate external USB-UART TX electrically from GPIO3 during DHT operation; TX-only firmware alone does not do so; review carrier with load power isolated |
| NodeMCU will not boot | Review GPIO0/2/15 strap resistors and connected modules with loads isolated; firmware cannot repair pre-boot electrical levels |
| TFT blank / pins conflict | Write-only software SPI map, reset/backlight/supply; no MISO on GPIO12; no touch/SD support |
| RAM-only / damaged history | Verify actual AT24C32 capacity, address/page size, bus and write/readback; export remaining rows; no persistence assumed |
| UTC unavailable / wrong | RTC battery/lost-power state, UTC setting, station NTP; verify module cell charging circuit; active timing does not use RTC |
| ETA missing / unrealistic | Need stable points and meaningful loss; plateau/gain produces no regression forecast; verify IM/scale/load before trusting estimates |
| Browser disconnected | Values are cached and commands disabled; inspect device locally. Browser connectivity is not a safety interlock |

Good samples never clear a latched fault. Reset with a batch returns to paused; resume is
separate. A saved interrupted session also recovers paused, not automatically heating.

Report software defects with board/profile, firmware commit, sanitized config and exact
steps. Do not include Wi-Fi passwords, tokens, personal data or unsafe live-power tests.
See [contributing](../../CONTRIBUTING.md), [security](../../SECURITY.md) and
[commissioning](../../production/commissioning.md).
