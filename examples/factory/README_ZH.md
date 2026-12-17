# 出厂工程

[English](README.md) | [简体中文](README_ZH.md)

## 功能

启动出厂桌面，提供音乐应用、[AIChats 入口](components/AIChats/README_ZH.md)和 [TF 卡媒体应用](APP_MEDIA_README_ZH.md)。

## 硬件需求

ESP32-C5-Touch-LCD-1.54 开发板。使用 AIChats 时需要 Wi-Fi。

## 怎么运行

使用 ESP-IDF `v5.5.5`，从本目录执行以下命令。

```bash
idf.py set-target esp32c5 build flash monitor
```

## 预期现象

开机进入出厂桌面。选择 AIChats 后重启进入小智，在小智界面双击 BOOT 返回出厂桌面。

## 常见问题

请烧录完整工程，使应用与资源分区保持一致。小智的两份构建输入应使用同一版本。
