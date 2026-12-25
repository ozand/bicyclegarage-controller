# Ride telemetry over BLE, version 1

Any cycling app can implement this optional service. The controller acts as a BLE peripheral and the app acts as the central. No BicycleGarage installation, cloud service or USB connection is required. The controller advertises the standard [OpenBikeControl](https://github.com/OpenBikeControl/openbikecontrol-protocol/blob/main/BLE.md) service and puts `BG StickS3` in the scan response. Discover the ride service after connecting. Filtering advertisements by the ride UUID can miss the controller.

| Attribute | UUID | Direction |
| --- | --- | --- |
| Ride service | `74e40000-aa41-4af6-94fa-3e22de5a7110` | Optional |
| Ride input | `74e40001-aa41-4af6-94fa-3e22de5a7110` | Host writes, with or without response |
| Ride events | `74e40002-aa41-4af6-94fa-3e22de5a7110` | Controller notifies |

## Choosing the integration

- An OpenBikeControl-only host subscribes to standard buttons and ignores the extension. Face clicks send the standard sequential shift pair. Side clicks request a specific ring using button 0x04 when the host supports it. A host supporting only the sequential pair cannot select a chainring independently.
- Subscribe to ride events before sending active telemetry. Hosts that cannot handle independent shifts should keep the standard button-only integration. Avoid sending active snapshots without a subscription.
- A host handling independent shifts subscribes to ride events and sends fresh active snapshots. Applying the command is the host's responsibility. Return the actual resulting state in the next snapshot, even at gear limits. Do not apply a second sequential shift for the same input. Keep the OpenBikeControl button subscription for standard workout and fallback actions.
- On disconnect discard pending commands and center steering. On reconnect discover services, restore subscriptions and send a fresh snapshot. If the extension is absent or stale, keep the standard controls usable.

## Host snapshots

Write a complete 20-byte value per packet. Integers in the payload are signed 16-bit little-endian. Use `-32768` (`00 80`) for missing readings, preserving measured zero. The header occupies the first four bytes.

| Byte | Value |
| --- | --- |
| 0 | Version 1 |
| 1 | Type 1 base or 2 details |
| 2 | For base, bit 0 active, bit 1 paused, bit 2 ERG. Send zero for details. Bits 3–7 are reserved. |
| 3 | Reserved, zero |

| Offset | Base | Details |
| --- | --- | --- |
| 4 | Gear number, starting at 1 | Distance remaining in climb, m |
| 6 | Gear count | Remaining ascent, m |
| 8 | Front chainring teeth | Upcoming gradient, tenths of a percent |
| 10 | Rear cog teeth | Draft benefit, percent |
| 12 | Power, W | Position, starting at 1 |
| 14 | Cadence, rpm | Group size including rider |
| 16 | Heart rate, bpm | Gap, tenths of a meter, positive ahead and negative behind |
| 18 | Current gradient, tenths of a percent | Trainer mode and target, signed watts (see below) |

The final details field advertises mode support. Send **−32768** for legacy hosts. For a free ride send **0** for SIM or **50…1000** for the target in ERG. During a structured workout send **−32767** for SIM or the negative target **−1…−32766** for ERG. Keep the base ERG bit consistent and set details flags to zero. A mode change clears the old target immediately. Stale data never authorizes mode selection. The measured power remains in the base packet at offset 12.

Send base every 500 ms, then details if available. Send an inactive base at the end of the ride. Details are accepted only after an active base. Each snapshot replaces all fields in its page. After more than 3 s without details, the controller clears the details page. After more than 3 s without a base, it clears both pages. Invalid lengths, unknown types, unsupported versions and reserved header bits do not refresh these timers. Validate physical ranges on the host. For values outside the wire range use missing instead of wrapping.

## Controller events

Each notification has three bytes, `[version=1, opcode, signed int8 value]`. Ignore malformed notifications and unknown opcodes.

| Opcode | Action | Value |
| --- | --- | --- |
| 1 | Shift rear cog | +1 harder (smaller cog), −1 easier (larger cog) |
| 2 | Shift front chainring | +1 harder (larger ring), −1 easier (smaller ring), 0 toggle on a double crankset |
| 3 | Request pass | 1, use the application's permitted side |
| 4 | Manual steering | −100 left through 0 centered to +100 right |
| 5 | Request trainer mode on a free ride | 0 SIM, 1 ERG |

Holding both built-in buttons sends an absolute mode request. Apply it only to an active free ride and return the actual mode and target in the next snapshots. Repeating a request for the current mode must leave it unchanged. Structured workouts retain control. G5 and G6 in ERG send OpenBikeControl Harder (0x30) and Easier (0x31). The host adjusts the target and reports it back.

Use `01 02 00` only for a host with double-chainring toggle support. Older hosts ignore this event. For instance, `01 02 ff` requests an easier front chainring. Steering is an absolute command. Expire it after one second without an update. Shifts and passes are one-shot events. Do not replay them after reconnecting.

## Independent simulator

Run `python scripts/producer.py` with the Python standard library to print the following example frames without scanning or connecting.

```text
01 01 01 00 0d 00 14 00 32 00 14 00 bb 00 52 00 94 00 e0 ff
01 02 00 00 80 0c 16 01 54 00 18 00 03 00 08 00 18 00 00 80
```

For a live demo, install the optional [Bleak](https://bleak.readthedocs.io/en/latest/api/client.html) package in a local virtual environment. Run `python scripts/producer.py --ble --seconds 30`. Add `--address DEVICE` to select a specific controller when multiple units advertise the same name. The demo models two chainrings and ten cogs, prints pass and steering events and updates the reported gearing on each valid shift. It does not control a trainer. It sends an inactive snapshot before a normal disconnect. Only the extension is exercised by this simulator.

## Checks

Compile `tests/telemetry.cpp` with the include directory on the compiler search path. The frozen vectors above exercise the firmware decoder. Synthetic checks cover invalid headers, stale and missing values, signed units, time rollover, inactive sessions and operation without extension packets. A live test still needs a controller and a BLE central to confirm notification delivery and fallback on the intended platforms.

## Optional diagnostics

Read characteristic `74e40003-aa41-4af6-94fa-3e22de5a7110` for seven bytes. These are version (1), flags, page (0-3), battery percent, gear number, front teeth and rear teeth. A value of 255 means unknown for the last four fields. Bits 0-5 indicate fresh base telemetry, active ride, IMU calibrated, 240x135 display dimensions, fresh details and microphone support. Bits 6 and 7 indicate a debounced G5 and G6 press respectively since connection or page change. A switch already held at connection must be released first. Microphone support does not mean recording is active. No host must read this field to operate the controller.
