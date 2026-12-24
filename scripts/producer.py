#!/usr/bin/env python3
"""Independent BLE ride simulator. Without --ble it only prints example frames."""

import argparse
import asyncio
import struct
import time

NAME = "BG StickS3"
SERVICE = "74e40000-aa41-4af6-94fa-3e22de5a7110"
INPUT = "74e40001-aa41-4af6-94fa-3e22de5a7110"
EVENT = "74e40002-aa41-4af6-94fa-3e22de5a7110"
MISSING = -32768
FRONT = (34, 50)
REAR = (32, 28, 25, 22, 20, 18, 16, 14, 12, 11)


def encode(kind, values, flags=0):
    """Encode physical values using None for unavailable integer fields."""
    if kind not in (1, 2) or not 0 <= flags <= 7 or len(values) != 8:
        raise ValueError("Invalid snapshot header or field count")
    if any(v is not None and not -32767 <= v <= 32767 for v in values):
        raise ValueError("Value outside signed telemetry range")
    return struct.pack("<4B8h", 1, kind, flags, 0,
                       *(MISSING if v is None else v for v in values))


def decode_event(packet):
    if len(packet) != 3 or packet[0] != 1:
        return None
    _, op, value = struct.unpack("<BBb", packet)
    if ((op in (1, 2) and value in (-1, 1)) or (op == 2 and value == 0) or
            (op == 3 and value == 1) or (op == 4 and -100 <= value <= 100)):
        return op, value
    return None


class Demo:
    def __init__(self):
        self.front = 1
        self.rear = 4

    def on_event(self, _sender, packet):
        event = decode_event(packet)
        if event is None:
            return
        op, value = event
        if op == 1:
            self.rear = max(0, min(len(REAR) - 1, self.rear + value))
        elif op == 2:
            self.front = 1 - self.front if value == 0 else max(0, min(len(FRONT) - 1, self.front + value))
        print(("rear", "front", "pass", "steer")[op - 1], value)

    def frames(self):
        # The simulated host ranks chainring/cog pairs by increasing ratio.
        ratios = sorted((f / r, f, r) for f in FRONT for r in REAR)
        front, rear = FRONT[self.front], REAR[self.rear]
        gear = ratios.index((front / rear, front, rear)) + 1
        base = encode(1, (gear, len(ratios), front, rear, 187, 82, 148, -32), 1)
        details = encode(2, (3200, 278, 84, 24, 3, 8, 24, None))
        return base, details


async def run(args):
    from bleak import BleakClient, BleakScanner

    if args.address:
        device = await BleakScanner.find_device_by_address(args.address)
    else:
        device = await BleakScanner.find_device_by_name(NAME)
    if device is None:
        raise SystemExit("Controller not found. Disconnect other hosts and check Bluetooth.")
    demo = Demo()
    async with BleakClient(device) as client:
        if client.services.get_service(SERVICE) is None:
            raise SystemExit("Ride extension unavailable. No writes were sent.")
        await client.start_notify(EVENT, demo.on_event)
        deadline = time.monotonic() + args.seconds
        try:
            while time.monotonic() < deadline and client.is_connected:
                start = time.monotonic()
                for frame in demo.frames():
                    await client.write_gatt_char(INPUT, frame, response=True)
                await asyncio.sleep(max(0, start + 0.5 - time.monotonic()))
        finally:
            if client.is_connected:
                await client.write_gatt_char(INPUT, encode(1, (None,) * 8), response=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ble", action="store_true", help="send to a real controller")
    parser.add_argument("--address", help="choose a specific Bluetooth address or OS UUID")
    parser.add_argument("--seconds", type=int, default=30)
    args = parser.parse_args()
    if args.seconds <= 0:
        parser.error("--seconds must be positive")
    if args.ble:
        asyncio.run(run(args))
    else:
        for frame in Demo().frames():
            print(frame.hex(" "))
