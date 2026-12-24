# Rebuild the K150 firmware

The v0.1.0 rebuild archive contains the controller source, `platformio.ini`, licenses and the matching Arduino core, board variant, SPI, Wire and BLE sources under `framework-source/`. You can modify the library and rebuild the complete firmware locally.

1. Extract the rebuild archive into a new directory. Install PlatformIO Core 6.2.0 and run `pio run -e sticks3` there. PlatformIO retrieves the pinned Espressif32 6.12.0 platform, SDK, compiler and M5Stack libraries. This does not open a serial port.
2. For a modified Arduino build, use a dedicated PlatformIO core directory (set `PLATFORMIO_CORE_DIR` before the first build). Check the installed `framework-arduinoespressif32` package is version `3.20017.241212+sha.dcc1105b`. Copy the supplied core or library sources over their matching paths inside that package, preserving the SDK and tools. Edit the sources as desired.
3. Run `pio run -e sticks3 -t clean` and `pio run -e sticks3`. PlatformIO recompiles and links the controller and library. For distribution, map the absolute packages directory and project directory to neutral names with GCC's `-ffile-prefix-map` in `PLATFORMIO_BUILD_FLAGS` and inspect the resulting images for local paths.
4. Follow [bundle preparation](update.md) with the newly built images. Build timestamps, paths and source changes affect the digest. Verify your own bundle and keep the original device backup.

The release used the Xtensa ESP32-S3 toolchain 8.4.0+2021r2-patch5 and PlatformIO tool-esptoolpy 2.40900.250804. The separate Linux installer uses esptool 5.7.0.
