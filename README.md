<div align="center">
  <h1>ESP32-C5-Touch-LCD-1.54</h1>
  <p><strong>ESP32-C5 development board with a 1.54-inch 240 × 240 touch LCD</strong></p>
  <p><strong>English</strong> | <a href="README_ZH.md">简体中文</a></p>
  <p>
    <a href="https://github.com/waveshareteam/ESP32-C5-Touch-LCD-1.54/actions/workflows/build.yml"><img alt="Build" src="https://github.com/waveshareteam/ESP32-C5-Touch-LCD-1.54/actions/workflows/build.yml/badge.svg"></a>
    <a href="https://github.com/waveshareteam/ESP32-C5-Touch-LCD-1.54/releases/latest"><img alt="Latest Release" src="https://img.shields.io/github/v/release/waveshareteam/ESP32-C5-Touch-LCD-1.54"></a>
    <a href="LICENSE"><img alt="License" src="https://img.shields.io/github/license/waveshareteam/ESP32-C5-Touch-LCD-1.54"></a>
  </p>
  <p>
    <a href="https://www.waveshare.net/shop/ESP32-C5-Touch-LCD-1.54.htm">🛒 Product</a> &middot;
    <a href="https://github.com/waveshareteam/ESP32-C5-Touch-LCD-1.54/releases/latest">📦 Firmware</a> &middot;
    <a href="examples/esp-idf/">🧩 ESP-IDF</a> &middot;
    <a href="examples/arduino/examples/">🔧 Arduino</a> &middot;
    <a href="examples/factory/README.md">📖 Documentation</a>
  </p>
  <p><img src="docs/images/ESP32-C5-Touch-LCD-1.54-1.webp" alt="ESP32-C5-Touch-LCD-1.54 development board" width="500"></p>
</div>


---

## ✨ Overview

This board provides dual-band Wi-Fi 6, Bluetooth LE, and a capacitive touch LCD. This repository contains peripheral examples, the factory project, and the schematic.

| Feature | Device / interface |
| --- | --- |
| MCU | ESP32-C5, single-core RISC-V up to 240 MHz |
| Memory | 32 MB Flash, 8 MB PSRAM (the current examples and factory image use a 16 MB Flash layout) |
| Display | 1.54-inch 240 × 240 capacitive touch LCD |
| Motion and time | BMI270 six-axis IMU, PCF85063A RTC |
| Other interfaces | Audio output, microSD, USB Type-C, user buttons, battery connector |

## 📦 Quick Start

1. If the [releases page](https://github.com/waveshareteam/ESP32-C5-Touch-LCD-1.54/releases) has a package for your example, download its `*-combined.zip`. You can also build from source using the example's README below.
2. Extract the archive, install esptool with `python -m pip install esptool`, and connect the board over USB.
3. Follow the package README to run `flash_combined.bat` (Windows) or `flash_combined.sh` (Linux) with the board's serial port.

See [`firmware/`](firmware/) for the factory firmware that restores the out-of-box demo.

## 🧪 Examples

### ESP-IDF

| Example | Main feature |
| --- | --- |
| [01_lvgl_demo](examples/esp-idf/01_lvgl_demo/) | Run the LVGL widgets demo. |
| [02_sd_card](examples/esp-idf/02_sd_card/) | Mount a microSD card over SPI and read back a test file. |
| [03_bmi270](examples/esp-idf/03_bmi270/) | Read acceleration and angular velocity from the BMI270. |
| [04_pcf85063](examples/esp-idf/04_pcf85063/) | Read the date and time from the PCF85063A RTC. |
| [05_mp3_play](examples/esp-idf/05_mp3_play/) | Play the MP3 tracks bundled with the example from SPIFFS. |

### Arduino

| Example | Main feature |
| --- | --- |
| [01_lvgl_demo](examples/arduino/examples/01_lvgl_demo/) | Run the LVGL widgets demo on the touch LCD. |
| [02_sd_card_test](examples/arduino/examples/02_sd_card_test/) | Test microSD file operations and transfer speed over SPI. |
| [03_audio_out](examples/arduino/examples/03_audio_out/) | Play the PCM audio bundled in `music.h` through I²S. |
| [04_bmi270](examples/arduino/examples/04_bmi270/) | Read acceleration and angular velocity from the BMI270. |
| [05_pcf85063_time](examples/arduino/examples/05_pcf85063_time/) | Read the PCF85063A RTC and initialize it if the date is invalid. |

The Arduino sketches share the libraries in [`examples/arduino/libraries/`](examples/arduino/libraries/).

## 🛠️ Development Environment

| Framework | Version | Examples |
| --- | --- | ---: |
| ESP-IDF | `v6.0.2` | 5 |
| Arduino-ESP32 | `3.3.10` | 5 |

The [factory project](examples/factory/) uses ESP-IDF `v5.5.5`.

## 📚 Resources

- [Schematic](hardware/schematic/)
- [Product page](https://www.waveshare.net/shop/ESP32-C5-Touch-LCD-1.54.htm)
- [Factory and media guides](examples/factory/README.md)

## 🤝 Support

- Example or repository problem: [open an issue](https://github.com/waveshareteam/ESP32-C5-Touch-LCD-1.54/issues/new/choose).
- Product usage, hardware, or order questions: [Waveshare support](https://service.waveshare.com/).

## 📄 License

Waveshare's original work in this repository uses Apache License 2.0. See [LICENSE](LICENSE). Third-party code retains its respective licenses.
