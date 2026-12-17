# 04_pcf85063

[English](README.md) | [简体中文](README_ZH.md)

## 功能

读取 PCF85063A 实时时钟的日期和时间。

## 硬件需求

- ESP32-C5-Touch-LCD-1.54 开发板

## 怎么运行

```bash
idf.py set-target esp32c5 build flash monitor
```

## 预期现象

串口监视器每秒打印一次 RTC 时间。

## 常见问题

此示例只读 RTC，并不设置时间。
