# Check your StickS3

These checks use the public example host and synthetic ride data. You can leave the trainer disconnected. Run commands from the repository root with Python 3.

## Check the example without hardware

Run `python scripts/producer.py`. Expect two 20-byte frames beginning with `01 01` and `01 02`. This checks the [telemetry example](protocol.md) without using Bluetooth.

## Check Bluetooth and reconnect

Use a StickS3 running the controller firmware. Close the cycling app, keep just one **BG StickS3** advertising nearby and leave it still for calibration. In a Python virtual environment, run the following commands with Bluetooth enabled.

```sh
python -m pip install bleak
python scripts/smoke.py
```

The test connects twice. It sends gear **16/22** with **50 × 17** teeth, checks the reported state and verifies that stale readings disappear after updates stop. Look for a final `PASS`. If discovery fails, disconnect other hosts, check Bluetooth permissions and try again.

## Check the buttons and screen

Run `python scripts/producer.py --ble --seconds 60`. Start on **Ride** outside workout mode. Wait for **50 × 20**, then try these actions in order. Allow the display to update between gestures.

| Action | Expected result |
| --- | --- |
| Click the face button once | Rear changes to 18 teeth |
| Double-click the face button | Rear returns to 20 teeth |
| Double-click the side button | Front changes to 34 teeth |
| Click the side button once | Front returns to 50 teeth |
| Hold the face button, release, then hold again | Climb shows 3,200 m remaining, then Group shows position 3 of 8 |

When the example exits, the controller should return to waiting for a connection. See the [button guide](controls.md) for timing and workout actions.

## Verify trainer modes on a compatible host

Use a free ride with virtual gears and a middle rear sprocket. The example sender above does not implement mode selection.

1. In SIM, tap G5 twice and check for two harder rear shifts. Two G6 taps should return to the original sprocket.
2. On Climb, hold the face and side buttons together for one second. Release both. The host should confirm ERG and the display should return to Ride with the current target.
3. At a 160 W target, tap G5 to request 170 W, then G6 to return to 160 W. Check the target against the host. Measured watts may differ.
4. Repeat the two-button hold on Group. Expect Ride to show SIM and the original gear. End the ride. Another hold must not change trainer mode.

## What still needs a rider

The example cannot measure battery endurance, readability on your handlebar, [voice recognition](voice.md) in a noisy room or trainer response under load. Check these separately. Test [steering](steering.md) while stationary and only if the trainer allows the bars to turn.
