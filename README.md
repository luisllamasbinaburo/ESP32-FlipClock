# ESP32-FlipClock

A mechanical split-flap clock for M5Stack displays. Four large cards show hours and minutes, two small cards show seconds and a row of amber ticks marks progress through the minute.

<p align="center"><img src="docs/images/demo.gif" width="432" alt="FlipClock on a simulated M5StickC Plus"></p>

![ESP32](https://img.shields.io/badge/platform-ESP32-blue)
![M5StickC Plus](https://img.shields.io/badge/device-M5StickC%20Plus-orange)
![Arduino](https://img.shields.io/badge/framework-Arduino-00979D)
![License](https://img.shields.io/badge/license-Apache--2.0-blue)

## Controls

| Gesture | Action |
|---|---|
| Tap A | Toggle 12-hour and 24-hour time |
| Hold A | Enter time setting |
| Tap B | Change palette |

### Setting the clock

Hold A until SET HOUR appears. Tap B to increment the hour. Tap A to switch to SET MIN and tap B to increment the minute. Tap A again to save and reset seconds to zero. In 12-hour mode, the AM or PM indicator stays visible during adjustment.

The sketch reads the built-in RTC on startup and checks it once per minute. Between checks it advances time using millis(). If the RTC cannot be read, the clock starts at midnight. Without a working RTC, manual settings last until the next reset. No Wi-Fi is required.

| 24-hour clock | Mid-flip | 12-hour clock |
|---|---|---|
| ![24-hour clock](docs/images/scene.png) | ![Mid-flip](docs/images/peak.png) | ![12-hour clock](docs/images/third.png) |

## How it works

Each changing digit has two stationary half-cards and a hinged leaf. Its projected height follows a cosine over 420 ms. The top folds away to reveal the new digit, then the back of the leaf drops into place over the old bottom half. The renderer darkens the turning face to suggest a moving shadow.

The ESP32 generates every frame in C++. The RGB565 canvas uses 64,800 bytes. Two eight-row DMA strips let the sketch prepare one strip while the display receives the other.

![Graphite, amber and ivory](docs/images/themes.png)

## Hardware and setup

| Board | Landscape output |
|---|---|
| M5StickC Plus | Native 240 × 135 |
| M5Stack Core2 | 320 × 180 centred on 320 × 240 |

1. Install the M5Stack board package in Arduino IDE and select your board.
2. Install [M5Unified](https://github.com/m5stack/M5Unified) and [M5GFX](https://github.com/m5stack/M5GFX), both version 0.3.1.
3. Open [FlipClock.ino](FlipClock/FlipClock.ino), select your serial port and upload.
4. Open the serial monitor at 115200 baud for memory usage and frame timing.

With Git, Arduino CLI and m5stack:esp32 2.0.8 installed, these commands compile a fresh checkout with local library copies.

~~~sh
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5GFX.git build/M5GFX
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5Unified.git build/M5Unified
arduino-cli compile --fqbn m5stack:esp32:stickc_plus --library build/M5GFX --library build/M5Unified FlipClock
arduino-cli compile --fqbn m5stack:esp32:core2 --library build/M5GFX --library build/M5Unified FlipClock
~~~

Physical display timing and button behaviour still need testing on a device.

## Configuration

Edit [Config.h](FlipClock/Config.h) and rebuild. InitialMode and InitialTheme select the starting mode and palette. InitialMode accepts 0 for 24 hours or 1 for 12 hours. InitialTheme accepts 0, 1 or 2. Brightness controls the backlight. MinFrameMs defaults to 25, which caps refresh at 40 FPS.

## Desktop simulator

The [simulator](tools/simulator/README.md) runs the same renderer as the ESP32. With CMake, a C++17 compiler and ImageMagick 7 on PATH, run the following in PowerShell.

~~~powershell
./tools/simulator/make_images.ps1
ctest --test-dir build -C Release --output-on-failure
~~~

~~~text
FlipClock/
├── FlipClock.ino    Display, DMA, buttons and serial output
├── Config.h          Shared settings
└── Scene.h / .cpp    Animation and rendering
tools/simulator/      Desktop demo and image export
tests/                CTest checks
docs/images/          Generated GIF and PNGs
~~~

## License

[Apache License 2.0](LICENSE). Based on the display and simulator code from [ESP32-SolarFlare](https://github.com/luisllamasbinaburo/ESP32-SolarFlare) and the bitmap lettering from [ESP32-EnterpriseD](https://github.com/luisllamasbinaburo/ESP32-EnterpriseD) by [Luis Llamas](https://www.luisllamas.es).
