# StickS3 verification, 2026-12-25

## Physical device

The target was identified by physical disconnection of the other Espressif board, stable USB path, ESP32-S3-PICO-1 package check and 8 MiB flash size. Two full flash reads matched before installation. The backup remains private to the maintenance account. All four programming regions passed esptool verification. NVS bytes were unchanged by writing.

The installed bundle digest from `scripts/update.py` is `54651ba1b9f4b7707fa4e2163f21b7d461c89907ddc87d26b8b00918e563d90e`. Rebuilding may change build timestamps. Always validate the actual bundle. PlatformIO reports 56,296 bytes of static RAM and 1,239,885 bytes of application flash.

On Fedora 45, Bleak 3.1.0 discovered **BG StickS3**. The test in `scripts/smoke.py` twice opened OpenBikeControl and the optional service. After subscribing to both channels and writing identity and telemetry, it read back [1,63,0,100,16,50,17]. This indicates both streams were fresh, IMU calibration finished and the firmware recognized a 240×135 display and microphone support. After 3.4 seconds without valid data it read [1,44,0,100,255,255,255]. A separate producer delivered a simulated 50×20 drivetrain.

## Software checks

The four portable C++ test programs passed with MSVC /W4 /WX. They exercise single and double clicks, ERG actions, unwired inputs, vibration and drift rejection, turn detection, telemetry expiry and local voice matching. Desktop integration in BicycleGarage passed 635 tests with 7 ignored. Coverage includes all 24 combinations on the compact 2×12 setup.

## Native ride on Fedora

The first simulator run rendered the course but BlueZ aborted the BLE connection. Two independent Bleak sessions subsequently passed. Two further launches of BicycleGarage connected in 1019 ms and 155 ms. The latter used the installed desktop executable without a separate scanner. Both produced status bytes [1,63,0,100,16,50,17] on repeated reads from the physical controller during the ride. The first successful run rendered 1,848 frames. This establishes live telemetry with a simulated trainer. It does not establish a connection success rate or resolve the initial radio abort.

The test used an isolated profile. No physical click was recorded during the demo. Button gestures, steering and voice recognition have software coverage only. The firmware maintenance window opened under GTK on Fedora.

## On-bike checks

The controller can run without USB data. Check unplugged runtime, display legibility and microphone sensitivity on the intended bike. Calibrate at rest and test turns while the trainer is stationary. External switches were intentionally left unwired. A successful GATT write alone does not demonstrate a button click or handling under real trainer load.
