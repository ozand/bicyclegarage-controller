# BicycleGarage Controller

A Bluetooth LE remote for the M5StickS3 (K150). Use it on battery with an OpenBikeControl host. A separate, versioned GATT service lets any host report ride data and handle front and rear shifts, passing and steering. No account, Wi-Fi, cloud service or USB connection to the riding computer is required.

## Install on M5StickS3 (K150)

[Download the firmware](https://github.com/ozand/bicyclegarage-controller/releases/latest) and follow the [Linux installation guide](docs/install.md). The firmware ZIP includes the four images and local tools. No compiler is required. Save a private backup before writing to the board.

## Wire two Hat2-Bus shifters

The current `sticks3` source build enables **G5 (+)** and **G6 (−)**. The original **v0.1.0 ZIP** has these inputs disabled. For external switches, [build from this branch](#build-and-test) and follow the [update guide](docs/update.md). The built-in buttons still work with nothing attached.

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

Hold the face button to cycle through **Ride → Climb → Group → Voice**. Pairing appears before connection.

| Display | What to look for |
| --- | --- |
| ![Pair via BLE with an amber indicator](docs/screenshots/pair.png) | **Pairing** — Select **BG StickS3** in your cycling app. The amber dot turns green when Bluetooth connects. The upper right shows battery charge. |
| ![Ride showing gear 16 of 22 and 50 and 17 teeth](docs/screenshots/ride.png) | **Ride** — Current firmware shows **SIM** during simulation. The host confirms gear **16/22**, a 50-tooth chainring and a 17-tooth rear sprocket. The bottom row shows power, cadence, heart rate and road grade. |
| ![Climb with 850 metres to the top and 58 metres of ascent left](docs/screenshots/climb.png) | **Climb** — There are **850 m** of road left to the summit and **58 m** of elevation to gain. Compare the upcoming **7.6%** grade with the current **4.2%** below. |
| ![Group showing 24 percent draft, third of eight, and a 2.4 metre gap](docs/screenshots/group.png) | **Group** — See the drafting benefit reported by the host, your position in the group and the gap in metres. Here you are **3rd of 8**. |
| ![Voice prompting the rider to train the Camera shortcut](docs/screenshots/voice.png) | **Voice** — Hold the face button, wait for **Speak now**, then say “camera”. Repeat for “lap”. [Voice training](docs/voice.md) runs locally and resets on reboot. |
| ![ERG showing 160 W target and 157 W measured](docs/screenshots/erg.png) | **ERG** — The target is **160 W**. The first reading below is the measured **157 W**. Press G5 to request 170 W or G6 to request 150 W. [All controls](docs/controls.md) |

These 240 × 135 screenshots come from the [firmware display code](src/display.cpp) rendered with M5GFX on a computer using sample telemetry. Missing readings appear as `--`.

## Start a ride

1. Turn the controller on and keep it still for one second after connecting. Select **BG StickS3** in the cycling app's Bluetooth device list. Only one host should control a ride at a time.
2. In BicycleGarage, select virtual gears and the actual cassette and chainrings. Start a ride outside ERG to use individual shifts. Allow the first telemetry update to arrive.
3. Click the face key once for a smaller rear sprocket, twice for a larger one. Click the side key once for the big ring, twice for the small ring. Power remains a system button.
4. Hold the face key to cycle **Ride → Climb → Group → Voice**. Hold the side key to leave Voice. On the other pages, hold the side key with the handlebar centered to recalibrate.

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
