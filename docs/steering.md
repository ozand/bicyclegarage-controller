# Handlebar control

Mount the StickS3 firmly on a handlebar that can turn. Center the bars and hold them still for at least one second at startup and after recalibration. A locked front end needs button control. Verify that turning right produces positive steering before riding.

## Sensor input

Call `Steering::update(now, gyroDps, manual)` for each fresh sample at 50–100 Hz. Use monotonic milliseconds and the signed rate around the vertical axis, in degrees per second. With acceleration pointing up at rest, the right-positive rate is `-dot(gyro, acceleration) / length(acceleration)`. Use a stable gravity estimate when vibration is significant. Reject invalid samples and reset on disconnect or a changed mount. The gyroscope does not measure absolute heading.

Calibration requires at least 25 samples spanning one second. Movement outside the stationary tolerance restarts it. The controller tracks slow bias near rest and applies a 40 ms low-pass filter. It ignores residual rates under 1.5 degrees per second. Unsigned time differences allow the millisecond clock to wrap.

## Commands

| Result | Meaning |
| --- | --- |
| 102 | No message |
| 101 | Request one pass on the host's permitted side |
| −100 to +100 | Manual steering percentage, positive to the right |
| 0 | Release steering |

In gesture mode a pass requires crossing `thresholdDeg` at 15 degrees per second or faster. The default is 9 degrees, adjustable from 5 to 30. A slow crossing disarms the gesture until the bars return. A second request requires at least 180 ms of quiet in the center band. Holding a turn cannot repeat the pass.

In manual mode the center band `deadbandDeg` defaults to 3 degrees. The controller scales output to full travel at the gesture threshold and refreshes the command every 100 ms while displaced. Returning to center sends zero. Invalid samples, a gap longer than 200 ms or a mode change reset calibration and release active steering on the next call. The receiver must also expire stale steering commands within one second, including when delivery stops entirely. Recalibrate with the handlebar centered if it drifts.

## Verification

Run the portable synthetic tests from the project root.

```sh
c++ -std=c++11 -Wall -Wextra -Werror -Iinclude tests/steering.cpp -o /tmp/bg-steering && /tmp/bg-steering
```

The tests cover interrupted calibration, timer rollover, vibration, bias changes, a slow turn followed by a jolt, threshold adjustment, one pass per gesture, both manual directions, centering, invalid samples and lost updates. Physical mounting, vibration and thresholds still require a test on the intended bike.
