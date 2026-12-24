# BicycleGarage Controller

A Bluetooth LE remote for the M5StickS3 (K150). Use it on battery with an OpenBikeControl host. A separate, versioned GATT service lets any host report ride data and handle front and rear shifts, passing and steering. No account, Wi-Fi, cloud service or USB connection to the riding computer is required.

## Start a ride

1. Turn the controller on and keep it still for one second after connecting. Select **BG StickS3** in the cycling app's Bluetooth device list. Only one host should control a ride at a time.
2. In BicycleGarage, select virtual gears and the actual cassette and chainrings. Start a ride outside ERG to use individual shifts. Allow the first telemetry update to arrive.
3. Click the face key once for a smaller rear sprocket, twice for a larger one. Click the side key once for the big ring, twice for the small ring. Power remains a system button.
4. Hold the face key to cycle **Ride → Climb → Group → Voice**. Hold the side key to leave Voice. On the other pages, hold the side key with the handlebar centered to recalibrate.

Independent shifts require a host that supports the [drivetrain extension](docs/protocol.md). Older hosts can use standard sequential shift buttons. The side key sends absolute chainring selection to compatible OBC hosts. Without an active extension, the device cannot infer the selected gear from button presses. Missing numbers appear as dashes.

## Features and limits

- [Buttons and optional external inputs](docs/controls.md). The default double-click window is 260 ms. Hold both keys to switch workout controls. An active host ERG flag also enables workout controls.
- [Steering](docs/steering.md). Short turns request a pass by default. Manual steering is a build option. Turn only on a mechanically suitable trainer.
- [Offline voice shortcuts](docs/voice.md). Enroll two short words locally for Camera and Lap. This experimental feature uses push-to-talk. Enrollment lasts until reboot or reset of the templates.
- [Independent telemetry and example host](docs/protocol.md). The demo does not need a BicycleGarage installation. BLE data is local and unencrypted. Use a trusted environment. The firmware does not control trainer resistance directly.
- [Backup and recovery](docs/recovery.md) and [maintenance updates](docs/update.md). Use USB only for development, maintenance or charging. The display dims during inactivity and reduces brightness below or at 10% charge. Battery runtime depends on brightness and connection usage.

## Build and test

Install PlatformIO Core and run `pio run -e sticks3`. Platform, board configuration and M5 libraries are pinned in [platformio.ini](platformio.ini). See [M5Stack hardware documentation](https://docs.m5stack.com/en/core/StickS3) and [OpenBikeControl BLE](https://github.com/OpenBikeControl/openbikecontrol-protocol/blob/main/BLE.md).

Optional build flags are `-DBG_DOUBLE_MS=260`, `-DBG_DIM_SECONDS=40` (0 disables idle dimming), `-DBG_MANUAL_STEER=1`, and `-DBG_EXTERNAL_UP=<pin>` / `-DBG_EXTERNAL_DOWN=<pin>` for momentary active-low switches. External inputs are disabled by default. Verify pin assignments and voltage before connecting external hardware.

Run the portable tests with a C++11 compiler from the project root.

```sh
set -e
for test in tests/*.cpp; do
  out=$(mktemp)
  c++ -std=c++11 -Wall -Wextra -Werror -Iinclude "$test" -o "$out"
  "$out"
  rm "$out"
done
python scripts/producer.py
```

With a single test device advertising and the optional Bleak package installed, run `python scripts/smoke.py`. It connects twice, writes synthetic telemetry, checks firmware status and verifies expiry. Disconnect the cycling application before testing. No BLE test proves physical key placement, display legibility, microphone accuracy or handlebar behavior.

[Implementation priorities](docs/backlog.md) · [Hardware verification](docs/verification.md)
