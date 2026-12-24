# Button controls

The face button below the screen operates the rear derailleur. The side button operates the front derailleur. The power button keeps its system function.

| Gesture | Ride | Workout |
| --- | --- | --- |
| Face, single click | Harder, smaller rear sprocket | Increase intensity |
| Face, double click | Easier, larger rear sprocket | Decrease intensity |
| Side, single click | Harder, larger chainring | Pause or resume |
| Side, double click | Easier, smaller chainring | Skip interval |
| Hold face | Next page | Next page |
| Hold side | Calibrate steering | Calibrate steering |
| Both buttons, short | Request a pass | Request a pass |
| Both buttons, hold | Enter workout controls | Leave workout controls |

Press both buttons together before releasing either. Hold for 650 ms to trigger a long press. Holding longer does not repeat the action. In workout mode, pause or resume depends on the latest host pause state. Switching modes discards pending single clicks.

The default double-click window is 260 ms, measured from the first release to the next press of the same key. Single clicks wait until this window ends or a different key is pressed. A double click sends only the easier command. The controller debounces both press and release for 20 ms. The firmware can change the window through the Controls.doubleMs field.

The button decoder emits logical actions. Independent front and rear shifts require a host supporting the drivetrain extension. With OpenBikeControl alone the face sends sequential shift up/down. The side key sends direct two-ring selection (0x04, values 3 and 2) if supported. A host should confirm the active gear from its own transmission state.

## Optional shifters

External buttons are disabled by default. No wiring is required. A board adapter can pass two additional logical pressed states to Controls.update as extUp and extDown. Leave these arguments false when the hardware is absent. Choose pins and electrical levels for the actual adapter before enabling it.

Each external button acts once as soon as its press stabilizes, without waiting for a second click. Up means harder and down means easier on the rear cassette. Workout mode maps them to intensity changes. Both external buttons together are ignored. Built-in gestures take priority. Release both external buttons before the next press.

## Run the portable tests

From the repository root with a C++11 compiler available, run

```sh
c++ -std=c++11 -Wall -Wextra -Werror -Iinclude tests/controls.cpp -o /tmp/bg-controls
/tmp/bg-controls
```

The tests cover bounce, timing, clock rollover, front and rear shifts, holds, chords, workout changes, pause, skip and unwired external inputs.
