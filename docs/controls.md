# Button controls

The face button below the screen operates the rear derailleur. The side button operates the front derailleur. The power button keeps its system function.

| Gesture | SIM | ERG |
| --- | --- | --- |
| Face, single click | Harder, smaller rear sprocket | +10 W or increase workout intensity |
| Face, double click | Easier, larger rear sprocket | −10 W or decrease workout intensity |
| Side, single click | Harder, larger chainring | Pause or resume |
| Side, double click | Easier, smaller chainring | Skip interval |
| Hold face | Next page | Next page |
| Hold side | Calibrate steering | Calibrate steering |
| Both buttons, short | Request a pass | Request a pass |
| Both built-in buttons, hold | Request ERG | Request SIM |

Press both buttons together before releasing either. Hold for 650 ms to trigger a long press. Holding longer does not repeat the action. During an active free ride, the host confirms the mode in telemetry. Open Ride to see **SIM** or **ERG** and the current target. In a structured workout the host selects the mode, so a hold displays **Workout locked**. For a legacy host this gesture changes only the local button layout. Pause or resume depends on the latest host pause state. Switching modes discards pending single clicks.

The default double-click window is 260 ms, measured from the first release to the next press of the same key. Single clicks wait until this window ends or a different key is pressed. A double click sends only the easier command. The controller debounces both press and release for 20 ms. The firmware can change the window through the Controls.doubleMs field.

The button decoder emits logical actions. Independent front and rear shifts require a host supporting the drivetrain extension. With OpenBikeControl alone the face sends sequential shift up/down. The side key sends direct two-ring selection (0x04, values 3 and 2) if supported. A host should confirm the active gear from its own transmission state.

## Optional shifters

The current StickS3 build reads two normally open switches on G5 (up) and G6 (down) with internal pull-ups. See the [Hat2-Bus wiring diagram](../README.md#wire-two-hat2-bus-shifters). The original v0.1.0 release leaves both inputs disabled.

Release both switches after connecting or changing pages. A closed switch at startup cannot shift the bike. Built-in gestures have priority. External inputs are inactive on the Voice page.

| External gesture | SIM | ERG |
| --- | --- | --- |
| Tap G5 (+) | Harder, smaller rear sprocket | +10 W or +5 percentage points of workout intensity |
| Tap G6 (−) | Easier, larger rear sprocket | −10 W or −5 percentage points of workout intensity |
| Press G5 and G6 together | Toggle the front chainring on a compatible host | Ignored |
| Hold either switch | Shift up to five times in the same direction | One adjustment |
| Double-tap G5 | Request a pass through the extension | Two increases |
| Double-tap G6 | Change camera on a compatible host | Two decreases |

For a front shift, overlap the two presses before the first rear shift fires. Release both switches before the next gesture. Adding a second finger after shifting has started stops the repeats without changing the front ring.

The StickS3 build enables double-tap shortcuts with `-DBG_EXTERNAL_SHORTCUTS=1`. A single tap waits for the double-click window (260 ms by default) after release. A hold shifts after 500 ms, then every 220 ms. A double tap sends only the shortcut. For faster rear changes, set the flag to `0` and rebuild. This sends the first shift on release or after 80 ms, whichever comes first, and starts repeats at 500 ms. Each tap then shifts independently. ERG always uses the fast timing without repeats. The steps above describe BicycleGarage. Other hosts set their own steps for OpenBikeControl Harder (0x30) and Easier (0x31).

The controller debounces the pair for 20 ms. Disconnecting or switching modes cancels pending gestures. The status flags report which external switches have been observed since the controls were reset. They indicate contact detection, not a confirmed gear change.

## Run the portable tests

From the repository root with a C++11 compiler available, run

```sh
c++ -std=c++11 -Wall -Wextra -Werror -Iinclude tests/controls.cpp -o /tmp/bg-controls
/tmp/bg-controls
```

The tests cover bounce, timing, clock rollover, front and rear shifts, holds, chords, workout changes, pause, skip and unwired external inputs.
