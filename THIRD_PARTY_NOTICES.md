# Third-party notices

The [MIT license](LICENSE) covers original BicycleGarage Controller work. Third-party components retain their own terms. Keep this file and the [license texts](licenses/) with redistributed firmware. The version references below describe the StickS3 build.

## Device and graphics libraries

| Component and source | Notice |
| --- | --- |
| [M5Unified](https://github.com/m5stack/M5Unified/tree/9aac9ffe76ad186583d9a155dc45bb98e551976c) | [MIT, M5Stack](licenses/M5Unified.txt) |
| [M5GFX](https://github.com/m5stack/M5GFX/tree/7b6f7d104c910a924e679af249334c17f8d132c3) | [MIT, M5Stack](licenses/M5GFX.txt) |
| [M5PM1](https://github.com/m5stack/M5PM1/tree/315d2899c863ae34b59197392b9f4c59490751ef) | [MIT, M5Stack Technology](licenses/M5PM1.txt) |
| [LovyanGFX](https://github.com/lovyan03/LovyanGFX) in M5GFX | [LovyanGFX, TFT_eSPI and Adafruit notices](licenses/LovyanGFX.txt) |

The display uses Font2 and the FreeSans Bold 9, 12 and 18 pt bitmap tables in [M5GFX Fonts](https://github.com/m5stack/M5GFX/tree/7b6f7d104c910a924e679af249334c17f8d132c3/src/lgfx/Fonts). The GFXFF directory includes the [Adafruit BSD notice](licenses/Adafruit-GFX.txt). The [Adafruit font conversion script](https://github.com/adafruit/Adafruit-GFX-Library/blob/master/fontconvert/makefonts.sh) identifies [GNU FreeFont](https://www.gnu.org/software/freefont/) as the typeface source. See [GPL v3](licenses/GPL-3.0.txt) and the [font exception for documents](licenses/Font-exception-2.0.txt).

## Arduino and Bluetooth

The firmware links [Arduino-ESP32 2.0.17](https://github.com/espressif/arduino-esp32/tree/2.0.17), PlatformIO package `3.20017.241212+sha.dcc1105b`. The core, SPI and Wire include work by the Arduino Team, Hristo Gochkov and Nicholas Zambetti under [LGPL 2.1 or later](licenses/LGPL-2.1.md). Individual source files retain their own notices. You may modify these libraries, rebuild the firmware with compatible replacements and debug those changes. The controller source and build configuration are available in the release source tree.

[ESP32 BLE Arduino 2.0.0](https://github.com/espressif/arduino-esp32/tree/2.0.17/libraries/BLE) ships with that framework under [Apache 2.0, copyright 2017 Neil Kolban](licenses/ESP32-BLE-Arduino.txt).

## Embedded SDK and runtime

[ESP-IDF 4.4.7](https://github.com/espressif/esp-idf/tree/v4.4.7) includes work by Espressif Systems and contributors under [Apache 2.0](licenses/Apache-2.0.txt), with separate terms for individual components. The same Apache license applies to the [Bluetooth controller](https://github.com/espressif/esp32c3-bt-lib/tree/e5c0f7256ecf5b5f8eb28c1793051a6b88f95124), [PHY](https://github.com/espressif/esp-phy-lib/tree/dcfdccf6cc2fc02d0886624b7998c890d1a19b28), [radio libraries](https://github.com/espressif/esp32-wifi-lib/tree/f2aae4d44ec7908013066e69d29b9948846c335c) and Mbed TLS (copyright The Mbed TLS Contributors, Apache option).

- [FreeRTOS Kernel 10.4.3](licenses/FreeRTOS.txt), [TinyUSB](licenses/TinyUSB.txt) and [Xtensa HAL](licenses/Xtensa-HAL.txt) include their own permission notices.
- The SDK includes [lwIP](licenses/lwIP.txt) and [wpa_supplicant](licenses/wpa_supplicant.txt) under BSD terms. A linked networking library does not indicate that the controller uses Wi-Fi.
- [newlib](licenses/COPYING.NEWLIB) collects the notices for its C library sources.
- The Xtensa GCC 8.4.0 runtime libraries use [GPL v3](licenses/GPL-3.0.txt) with the [GCC Runtime Library Exception 3.1](licenses/GCC-exception-3.1.txt) where specified by GCC.

The upstream license texts preserve public author credits. The optional host-side development and installation tools are installed separately.
