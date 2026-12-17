<div align="center">
  <h1>ESP32-C5-Touch-LCD-1.54</h1>
  <p><strong>搭载 1.54 英寸 240 × 240 触摸 LCD 的 ESP32-C5 开发板</strong></p>
  <p><a href="README.md">English</a> | <strong>简体中文</strong></p>
  <p>
    <a href="https://github.com/waveshareteam/ESP32-C5-Touch-LCD-1.54/actions/workflows/build.yml"><img alt="构建" src="https://github.com/waveshareteam/ESP32-C5-Touch-LCD-1.54/actions/workflows/build.yml/badge.svg"></a>
    <a href="https://github.com/waveshareteam/ESP32-C5-Touch-LCD-1.54/releases/latest"><img alt="最新版本" src="https://img.shields.io/github/v/release/waveshareteam/ESP32-C5-Touch-LCD-1.54"></a>
    <a href="LICENSE"><img alt="许可证" src="https://img.shields.io/github/license/waveshareteam/ESP32-C5-Touch-LCD-1.54"></a>
  </p>
  <p>
    <a href="https://www.waveshare.net/shop/ESP32-C5-Touch-LCD-1.54.htm">🛒 产品</a> &middot;
    <a href="https://github.com/waveshareteam/ESP32-C5-Touch-LCD-1.54/releases/latest">📦 固件</a> &middot;
    <a href="examples/esp-idf/">🧩 ESP-IDF</a> &middot;
    <a href="examples/arduino/examples/">🔧 Arduino</a> &middot;
    <a href="examples/factory/README_ZH.md">📖 文档</a>
  </p>
  <p><img src="docs/images/ESP32-C5-Touch-LCD-1.54-1.webp" alt="ESP32-C5-Touch-LCD-1.54 开发板" width="500"></p>
</div>


---

## ✨ 概述

这款开发板提供双频 Wi-Fi 6、蓝牙 LE 和电容触摸屏。本仓库提供外设示例、出厂工程和原理图。

| 功能 | 器件或接口 |
| --- | --- |
| MCU | ESP32-C5，单核 RISC-V，最高 240 MHz |
| 存储器 | 32 MB Flash，8 MB PSRAM（现有示例与出厂镜像使用 16 MB Flash 布局） |
| 显示 | 1.54 英寸 240 × 240 电容触摸 LCD |
| 传感器与时钟 | BMI270 六轴 IMU、PCF85063A RTC |
| 其他接口 | 音频输出、TF 卡、USB Type-C、按键、电池接口 |

## 📦 快速开始

1. 如[固件发布页](https://github.com/waveshareteam/ESP32-C5-Touch-LCD-1.54/releases)已提供示例，从中下载对应的 `*-combined.zip`。也可按下方示例的 README 从源码编译。
2. 解压固件包，通过 `python -m pip install esptool` 安装 esptool，再用 USB 连接开发板。
3. 按固件包自带说明运行 `flash_combined.bat`（Windows）或 `flash_combined.sh`（Linux），并传入开发板对应的串口。

恢复开箱演示所用的出厂固件见 [`firmware/`](firmware/)。

## 🧪 示例

### ESP-IDF

| 示例 | 主要功能 |
| --- | --- |
| [01_lvgl_demo](examples/esp-idf/01_lvgl_demo/) | 运行 LVGL 控件演示。 |
| [02_sd_card](examples/esp-idf/02_sd_card/) | 通过 SPI 挂载 TF 卡并读回测试文件。 |
| [03_bmi270](examples/esp-idf/03_bmi270/) | 读取 BMI270 的加速度和角速度。 |
| [04_pcf85063](examples/esp-idf/04_pcf85063/) | 读取 PCF85063A 实时时钟的日期和时间。 |
| [05_mp3_play](examples/esp-idf/05_mp3_play/) | 从 SPIFFS 播放示例随附的 MP3 曲目。 |

### Arduino

| 示例 | 主要功能 |
| --- | --- |
| [01_lvgl_demo](examples/arduino/examples/01_lvgl_demo/) | 在触摸 LCD 上运行 LVGL 控件演示。 |
| [02_sd_card_test](examples/arduino/examples/02_sd_card_test/) | 通过 SPI 测试 TF 卡文件操作和读写速度。 |
| [03_audio_out](examples/arduino/examples/03_audio_out/) | 通过 I²S 播放 `music.h` 自带的 PCM 音频。 |
| [04_bmi270](examples/arduino/examples/04_bmi270/) | 读取 BMI270 的加速度和角速度。 |
| [05_pcf85063_time](examples/arduino/examples/05_pcf85063_time/) | 读取 PCF85063A 实时时钟，日期无效时初始化时间。 |

Arduino 草图共用 [`examples/arduino/libraries/`](examples/arduino/libraries/) 中的库。

## 🛠️ 开发环境

| 开发框架 | 版本 | 示例数 |
| --- | --- | ---: |
| ESP-IDF | `v6.0.2` | 5 |
| Arduino-ESP32 | `3.3.10` | 5 |

[出厂工程](examples/factory/README_ZH.md)使用 ESP-IDF `v5.5.5`。

## 📚 资料

- [原理图](hardware/schematic/)
- [产品页](https://www.waveshare.net/shop/ESP32-C5-Touch-LCD-1.54.htm)
- [出厂工程与媒体应用说明](examples/factory/README_ZH.md)

## 🤝 支持

- 产品使用、硬件或订单问题：[微雪技术支持](https://service.waveshare.com/)。

## 📄 许可证

本仓库的微雪原创内容采用 Apache License 2.0，详见 [LICENSE](LICENSE)。第三方代码沿用各自的许可证。
