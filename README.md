# BicycleGarage Controller

Turn an **M5StickS3 (K150)** into a battery-powered Bluetooth LE cycling remote. Shift virtual gears in **SIM**, adjust a power target in **ERG** and watch live ride data on the handlebar. The cycling app controls the trainer. The StickS3 sends button events and displays the readings the app returns.

| SIM · virtual drivetrain | ERG · free ride |
| --- | --- |
| ![SIM, virtual gear 16 of 22, 50 by 17 teeth](docs/screenshots/ride.png) | ![ERG active, 160 W target and 157 W measured](docs/screenshots/erg.png) |
| **GEAR** ranks the available ratios. **FRONT** and **REAR** show the virtual tooth counts. | **TARGET POWER** is the requested load. **WATTS** below is measured power. |

[On the bike](#on-the-bike) · [Start a ride](#start-a-ride) · [Wire external shifters](#wire-two-hat2-bus-shifters) · [Switch modes](#switch-sim-and-erg) · [Screen guide](#on-the-sticks3)

## On the bike

The StickS3 sits above the stem, with a small push button on each brake hood. The wires run from the buttons to the controller. The controller talks to the cycling app over Bluetooth LE.

| Rider’s view | SIM display |
| --- | --- |
| [![Drop bars with a StickS3 between the hoods and a laptop running BicycleGarage](docs/photos/cockpit.jpg)](docs/photos/cockpit.jpg) | [![Mounted StickS3 showing BLE linked and virtual gear 17 of 22](docs/photos/sim-display.jpg)](docs/photos/sim-display.jpg) |
| The two blue buttons sit within thumb reach. | **34 × 11** is the virtual gear selected in the app. |
| **External switch** | **Controller mount** |
| [![Blue tactile switch taped to the inside of a brake hood with two wires](docs/photos/hood-switch.jpg)](docs/photos/hood-switch.jpg) | [![StickS3 lifted off the mount to show the retaining clips and attached switch leads](docs/photos/mount.jpg)](docs/photos/mount.jpg) |
| A close-up of the temporary switch placement. See the [wiring diagram](#wire-two-hat2-bus-shifters). | The controller lifts off the mount with the switch leads still attached. |

## Install on M5StickS3 (K150)

- **For the screens and controls shown here**, [build the current firmware](#build-and-test) and follow the [update guide](docs/update.md). Save a private backup before flashing.
- **For the original prebuilt firmware**, [download v0.1.0](https://github.com/ozand/bicyclegarage-controller/releases/tag/v0.1.0) and follow the [Linux installation guide](docs/install.md). This ZIP has G5 and G6 disabled.

An OpenBikeControl host can use the basic buttons. Independent front and rear shifts, mode changes and live readings require compatible [host extensions](docs/protocol.md). No account, Wi-Fi or USB connection to the riding computer is required.

## Wire two Hat2-Bus shifters

The current `sticks3` build enables **G5 (+)** and **G6 (−)**. The built-in buttons still work without external switches.

Power off the StickS3 and unplug USB before wiring. Use two normally open momentary switches. Match the labels on the back of the K150 to the [Hat2-Bus pin map](https://docs.m5stack.com/en/core/StickS3). The diagram follows the printed legend with the connector at the top.

```text
             Column 1     2       3      4     5    6    7       8
Even pins (2–16)   G5     G4      G6     G7    G43  G44  G2      G3
Odd pins  (1–15)   GND    EXT_5V  BOOT   G1    G8   BAT  3V3_L2  5V_IN

G5  (pin 2) ────[ + switch ]────┐
                                ├──── GND (pin 1)
G6  (pin 6) ────[ − switch ]────┘
```

Connect each switch between its signal and the shared ground. **Leave all power pins and BOOT disconnected.** Both inputs use internal pull-ups. For a four-leg switch, use a continuity meter to select two legs that connect only while pressed.

With the bike stationary, connect over BLE and start a ride outside ERG. Select a middle rear sprocket. Press **+** for a smaller sprocket (harder), release, then press **−** for a larger one (easier). One tap shifts on release or after 80 ms, whichever comes first after debouncing. Two quick taps shift twice. OpenBikeControl-only hosts get sequential shifts.

| External action | SIM with virtual gears |
| --- | --- |
| Hold + or − | Up to five rear shifts, with repeats starting at 500 ms |
| Press both together | Toggle the front ring on a compatible double drivetrain |
| Double-tap + or − | Shift twice in the same direction |

See [shifter timing and compatibility](docs/controls.md#optional-shifters). The Voice page ignores both external switches. If the screen says **Release G5** or **Release G6** at startup, release both switches. If the message stays on, power off and check for a switch wired across two permanently connected legs.

## Switch SIM and ERG

During a free ride with a compatible host, hold the **face and side buttons** together on Ride, Climb or Group. Hold for **650 ms** from the second press, then release both. **Request ERG** or **Request SIM** means the controller has sent a request. Once the host confirms, the display returns to Ride with **ERG active** and the target watts or **SIM active** and the gear. If **No confirmation** appears, check the host before retrying. Repeat to go back. The two external switches together still control the front ring in SIM.

| Mode shown on Ride | G5 (+) | G6 (−) | Main readout |
| --- | --- | --- | --- |
| SIM with virtual gears | Harder rear gear | Easier rear gear | Gear and tooth counts |
| ERG on a free ride | +10 W | −10 W | TARGET POWER in watts |
| ERG in a structured workout | +5 percentage points | −5 percentage points | WORKOUT TARGET in watts |

BicycleGarage limits the free-ride target to 50–1000 W. At 160 W, one G5 press requests 170 W. The **WATTS** field below shows measured power, which can differ from the target. In ERG, holding a switch makes one adjustment and pressing both together has no effect. Structured workouts control their own mode.

Older hosts without mode support can still use the local workout button layout. **KEYS** indicates that layout alone. A host without target telemetry cannot display a confirmed target. See the [protocol](docs/protocol.md#controller-events).

## On the StickS3

Hold the face button to cycle through **Ride → Climb → Group → Voice**. The [SIM and ERG examples above](#bicyclegarage-controller) show the two free-ride layouts. Climb and Group keep the current mode and any confirmed ERG target in the header.

| Display | What to look for |
| --- | --- |
| ![Pair via BLE with an amber indicator](docs/screenshots/pair.png) | **Pairing** — Select **BG StickS3** in the cycling app. The amber dot turns green when connected. The top right shows estimated battery charge. |
| ![SIM after G5, gear 18 of 22, 50 by 15 teeth](docs/screenshots/shift.png) | **One rear shift** — From 50×17, tap G5 once to reach 50×15 on this example cassette. **16/22 → 18/22** is one shift. The intermediate ratio belongs to the other chainring. |
| ![Structured workout with a 180 W target and 178 W measured](docs/screenshots/workout.png) | **Workout** — The host sets the interval target. G5 and G6 adjust workout intensity in five percentage point steps. |
| ![Climb in SIM with 850 metres to the top and 58 metres of ascent left](docs/screenshots/climb.png) | **Climb** — **850 m** to the summit, **58 m** still to climb. Compare the next **7.6%** grade with the current **4.2%** below. |
| ![Group with a 160 W ERG target, 24 percent draft and a 2.4 metre gap](docs/screenshots/group.png) | **Group** — The host reports **24%** draft, position **3 of 8** and a **2.4 m** gap. The target stays visible above. |
| ![Voice prompting the rider to train the Camera shortcut](docs/screenshots/voice.png) | **Voice** — Hold the face button, wait for **Speak now**, then say “camera”. Repeat for “lap”. [Voice training](docs/voice.md) runs locally and resets on reboot. |

These 240 × 135 screenshots come from the [firmware display code](src/display.cpp) rendered with M5GFX on a computer using sample telemetry. Missing readings appear as `--`.

## Start a ride

1. Turn the controller on and keep it still for one second after connecting. Select **BG StickS3** in the cycling app's Bluetooth device list. Only one host should control a ride at a time.
2. In BicycleGarage, open **Settings → General → Gears → Virtual gears**. Choose the number of rear sprockets. For a 12-speed double, try the seventh sprocket counting from the smallest and the small front ring. Enter the actual tooth counts, for example **20 rear** and **34 front**. The seventh sprocket varies by cassette.
3. Leave the chain on that physical pair. Start a free ride in **SIM** and wait for telemetry. The remote shows the **virtual** pair, so it may read **50×17** while the bike stays on **34×20**.
4. Click the face key once for a smaller rear sprocket, twice for a larger one. Click the side key once for the big ring, twice for the small ring. Power remains a system button.
5. Hold the face key to cycle **Ride → Climb → Group → Voice**. Hold the side key to leave Voice. On the other pages, hold the side key with the handlebar centered to recalibrate.

Independent shifts require a host that supports the [drivetrain extension](docs/protocol.md). Older hosts can use standard sequential shift buttons. The side key sends absolute chainring selection to compatible OBC hosts. Without an active extension, the device cannot infer the selected gear from button presses. Missing numbers appear as dashes.

## Features and limits

- [Buttons and optional external inputs](docs/controls.md). The built-in keys have a 260 ms double-click window. Hold both built-in buttons to [request SIM or ERG](#switch-sim-and-erg).
- [Steering](docs/steering.md). Short turns request a pass by default. Manual steering is a build option. Turn only on a mechanically suitable trainer.
- [Offline voice shortcuts](docs/voice.md). Enroll two short words locally for Camera and Lap. This experimental feature uses push-to-talk. Enrollment lasts until reboot or reset of the templates.
- [Independent telemetry and example host](docs/protocol.md). The demo does not need a BicycleGarage installation. BLE data is local and unencrypted. Use a trusted environment. The firmware does not control trainer resistance directly.
- [Backup and recovery](docs/recovery.md) and [maintenance updates](docs/update.md). Use USB only for development, maintenance or charging. The display dims after 40 seconds without input while waiting or paused. At 10% or less the active display also uses lower brightness. The charge percentage is estimated from battery voltage and may change under load or during charging. The 5 V accessory output is off in this build. Passive buttons need no external power. Bluetooth stays available while dimmed. Use the power button to shut down between rides.

## Build and test

For the matching Arduino sources, see the [rebuild guide](docs/rebuild.md). Install PlatformIO Core and run `pio run -e sticks3`. Platform, board configuration and M5 libraries are pinned in [platformio.ini](platformio.ini). See [M5Stack hardware documentation](https://docs.m5stack.com/en/core/StickS3) and [OpenBikeControl BLE](https://github.com/OpenBikeControl/openbikecontrol-protocol/blob/main/BLE.md).

Optional build flags are `-DBG_DOUBLE_MS=260`, `-DBG_DIM_SECONDS=40` (0 disables idle dimming) and `-DBG_MANUAL_STEER=1`. To assign SIM double-taps to passing (G5) and camera (G6), change `-DBG_EXTERNAL_SHORTCUTS=0` to `-DBG_EXTERNAL_SHORTCUTS=1` and rebuild. This adds the double-tap wait to single shifts. To free G5 and G6 for another accessory, remove the `BG_EXTERNAL_UP` and `BG_EXTERNAL_DOWN` flags in `platformio.ini` and rebuild.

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

[Check your controller](docs/verification.md) · [Contributing](CONTRIBUTING.md) · [Report a security issue](SECURITY.md)

## License

The original controller firmware, tools and documentation are available under the [MIT License](LICENSE). Bundled libraries, fonts and platform components retain their [own terms](THIRD_PARTY_NOTICES.md).
