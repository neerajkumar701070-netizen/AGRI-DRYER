# Quick start

## First, without hardware

From the repository root, with Python 3.9+ and `g++`:

```sh
python3 scripts/check.py
python3 scripts/run_dashboard.py --host 0.0.0.0 --port 8080
```

Open `http://localhost:8080` on that same computer, or use the hosted Live Preview. The
**Interactive simulation** banner must be visible. Select **Enable demo controls**, then
**Start drying**. Use the demo lab to open a door or inject a fault. Restore repairs the
synthetic instruments but does not reset a fault or resume heating. Advance simulates ten
minutes of controller steps with accelerated synthetic mass loss; it is not a physical model.

## Embedded simulation

1. Install PlatformIO from the [main README](../../README.md), build the matching `*-full`
   environment and upload with all actuator power disconnected.
2. Open the local serial console at 115200 baud. Wait roughly six seconds for instruments.
3. With no station SSID configured, note the randomly named **AgriDry-…** AP, its private
   password and the per-boot 32-character control token. Keep these local.
4. Join the AP and open the printed `http://` address. A phone may warn that this Wi-Fi has
   no internet; that is expected. Do not allow it to silently switch to a different network.
5. The page starts **read-only**. Enter the token under Local access to enable permitted
   actions. The browser never grants physical-output permission.
6. Confirm **SIMULATED READINGS** and **DISARMED** before trying a session.

AP credentials and tokens change after reboot. Optional private station configuration is
in [configuration](../configuration.md); never put real credentials in a public repository.
Device HTTP is unencrypted. Use a trusted isolated local network only.

## First real-instrument session

Do not skip [commissioning](../../production/commissioning.md). Review the full board pin
map, copy the disarmed full config, and confirm **hardware profile / physical outputs OFF**.
Buzzer and display can operate while outputs are off. Verify door/airflow inputs and each
sensor using independent instruments, then perform [calibration](calibration.md).

NodeMCU needs more than a firmware setting: its external USB-UART TX must be electrically
isolated/tri-stated from RX/GPIO3 during DHT use using a reviewed hardware arrangement.
TX-only Serial does not isolate that external transmitter. See the [pin-map warning](../PIN-MAP.md).
On NodeMCU physical full mode, RX/GPIO3 belongs to the outdoor DHT: serial is **TX-only**.
Disconnect that DHT data connection during uploads; use web or keypad for controls afterward.
S3 has its own map and USB configuration. Never flash a different board's firmware.

A successful compile, a ready indicator or a model-target alarm is not deployment approval.
Return to the [manual index](README.md) for batch checks and operating limits.
