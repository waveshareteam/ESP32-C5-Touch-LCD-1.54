# 02_sd_card_test

[English](README.md) | [简体中文](README_ZH.md)

## 功能

通过 SPI 测试 TF 卡文件操作和读写速度。

## 硬件需求

- ESP32-C5-Touch-LCD-1.54 开发板
- FAT 格式的 TF 卡

## 怎么运行

将 Arduino IDE 项目文件夹设为 [`examples/arduino/`](../../)，选择 **ESP32C5 Dev Module**，按 [product.json](../../../../.github/product.json) 设置 Flash Size 为 16MB、启用 PSRAM 和 USB CDC On Boot，Partition Scheme 选 **16M Flash (3MB APP/9.9MB FATFS)**。使用首页列出的 Arduino-ESP32 版本上传草图，串口监视器设为 115200。

## 预期现象

串口监视器显示卡类型、容量、文件测试结果和读写用时。

## 常见问题

若挂载失败，请检查 TF 卡的插入和 FAT 格式。示例向 `arduino_test/` 写入测试文件。
