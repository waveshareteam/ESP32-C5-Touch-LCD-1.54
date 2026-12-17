# 03_audio_out

[English](README.md) | [简体中文](README_ZH.md)

## 功能

通过 I²S 播放 `music.h` 自带的 PCM 音频。

## 硬件需求

- ESP32-C5-Touch-LCD-1.54 开发板
- 连接到板载扬声器接口的扬声器

## 怎么运行

将 Arduino IDE 项目文件夹设为 [`examples/arduino/`](../../)，选择 **ESP32C5 Dev Module**，按 [product.json](../../../../.github/product.json) 设置 Flash Size 为 16MB、启用 PSRAM 和 USB CDC On Boot，Partition Scheme 选 **16M Flash (3MB APP/9.9MB FATFS)**。使用首页列出的 Arduino-ESP32 版本上传草图，串口监视器设为 115200。

## 预期现象

板载扬声器接口输出音频。

## 常见问题

暂无。
