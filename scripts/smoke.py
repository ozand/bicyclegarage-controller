"""Verify the live BLE contract and disconnect recovery on an isolated StickS3."""
import asyncio
from bleak import BleakClient, BleakScanner
from producer import NAME, SERVICE, INPUT, EVENT, encode

STATUS = SERVICE.replace("0000-", "0003-", 1)
OBC = "d273f680-d548-419d-b9d1-fa0472345229"
BUTTONS = OBC.replace("f680", "f681")
APP = OBC.replace("f680", "f683")


async def test():
    device = await BleakScanner.find_device_by_name(NAME, timeout=10)
    if not device:
        raise RuntimeError("BG StickS3 not advertising")
    for attempt in range(2):
        async with BleakClient(device, timeout=15) as client:
            assert client.services.get_service(OBC) and client.services.get_service(SERVICE)
            await client.start_notify(BUTTONS, lambda _, b: print("OBC", b.hex()))
            await client.start_notify(EVENT, lambda _, b: print("Event", b.hex()))
            await client.write_gatt_char(APP, b'\x04\x01\x04Test\x011\x02\x01\x02', response=True)
            async def status():
                data = await client.read_gatt_char(STATUS)
                print("Status", list(data), flush=True)
                return data
            await asyncio.sleep(.5)
            assert not (await status())[1] & 3
            for _ in range(5):
                await client.write_gatt_char(INPUT, encode(1,(16,22,50,17,187,82,148,-32),1),response=True)
                await client.write_gatt_char(INPUT, encode(2,(3200,278,84,24,3,8,24,None)),response=False)
                await asyncio.sleep(.45)
            data = await status()
            assert data[0]==1 and data[1]&31==31 and data[4:]==bytes([16,50,17])
            await client.write_gatt_char(INPUT,b'bad',response=True)
            await asyncio.sleep(3.4)
            data=await status()
            assert not data[1]&3 and data[4:]==b'\xff'*3
        await asyncio.sleep(1)
    print("PASS: OpenBikeControl, telemetry, IMU ready, display dimensions, stale data and reconnect")


if __name__ == '__main__':
    asyncio.run(test())
