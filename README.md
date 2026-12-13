# ESP32-Atom

A rotating atomic illustration with a shaded nucleus and three luminous paths. This is a stylized animation. The paths and point cloud do not represent measured electron positions or quantum probability densities.

<p align="center"><img src="docs/images/demo.gif" width="275" alt="Atom animation on a simulated M5StickC Plus"></p>

![ESP32](https://img.shields.io/badge/platform-ESP32-blue)
![M5StickC Plus](https://img.shields.io/badge/device-M5StickC%20Plus-orange)
![Arduino](https://img.shields.io/badge/framework-Arduino-00979D)
![License](https://img.shields.io/badge/license-Apache--2.0-blue)

## Controls

| Gesture | Action |
|---|---|
| Tap A | Cycle the three modes shown below |
| Hold A | Pause or resume |
| Tap B | Change palette |

| Orbit trails | Nucleus close-up | Point cloud |
|---|---|---|
| ![Orbit trails](docs/images/scene.png) | ![Nucleus close-up](docs/images/peak.png) | ![Point cloud](docs/images/third.png) |

## How it works

The nucleus contains fourteen shaded spheres sorted from back to front. The renderer splits each tilted ellipse into two halves. It draws the distant halves first, then the nucleus and finally the near halves. A moving highlight and a fading tail travel along each path. The third mode scatters points around each ellipse.

The ESP32 generates every frame in C++. The RGB565 canvas uses 64,800 bytes. Two eight-row DMA strips let the sketch prepare one strip while the display receives the other.

![Cyan and violet, mint, sunset](docs/images/themes.png)

## Hardware and setup

| Board | Portrait output |
|---|---|
| M5StickC Plus | Native 135 × 240 |
| M5Stack Core2 | 180 × 320 centred on 240 × 320 |

1. Install the M5Stack board package in Arduino IDE and select your board.
2. Install [M5Unified](https://github.com/m5stack/M5Unified) and [M5GFX](https://github.com/m5stack/M5GFX), both version 0.3.1.
3. Open [Atom.ino](Atom/Atom.ino), select your serial port and upload.
4. Open the serial monitor at 115200 baud for memory usage and frame timing.

With Git, Arduino CLI and m5stack:esp32 2.0.8 installed, these commands compile a fresh checkout with local library copies.

~~~sh
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5GFX.git build/M5GFX
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5Unified.git build/M5Unified
arduino-cli compile --fqbn m5stack:esp32:stickc_plus --library build/M5GFX --library build/M5Unified Atom
arduino-cli compile --fqbn m5stack:esp32:core2 --library build/M5GFX --library build/M5Unified Atom
~~~

Physical display timing and button behaviour still need testing on a device.

## Configuration

Edit [Config.h](Atom/Config.h) and rebuild. InitialMode and InitialTheme select the starting mode and palette. Each accepts 0, 1 or 2. Brightness controls the backlight. MinFrameMs defaults to 25, which caps refresh at 40 FPS.

## Desktop simulator

The [simulator](tools/simulator/README.md) runs the same renderer as the ESP32. With CMake, a C++17 compiler and ImageMagick 7 on PATH, run the following in PowerShell.

~~~powershell
./tools/simulator/make_images.ps1
ctest --test-dir build -C Release --output-on-failure
~~~

~~~text
Atom/
├── Atom.ino    Display, DMA, buttons and serial output
├── Config.h          Shared settings
└── Scene.h / .cpp    Animation and rendering
tools/simulator/      Desktop demo and image export
tests/                CTest checks
docs/images/          Generated GIF and PNGs
~~~

## License

[Apache License 2.0](LICENSE). Based on the display and simulator code from [ESP32-SolarFlare](https://github.com/luisllamasbinaburo/ESP32-SolarFlare) by [Luis Llamas](https://www.luisllamas.es).
