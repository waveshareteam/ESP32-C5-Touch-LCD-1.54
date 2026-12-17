# 05_mp3_play

[English](README.md) | [简体中文](README_ZH.md)

## 功能

从 SPIFFS 播放示例随附的 MP3 曲目。

## 硬件需求

- ESP32-C5-Touch-LCD-1.54 开发板
- 连接到板载扬声器接口的扬声器

## 怎么运行

```bash
idf.py set-target esp32c5 build flash monitor
```

## 预期现象

在屏幕上打开音乐应用，选择曲目即可播放。

## 常见问题

请烧录完整工程，确保 SPIFFS 音乐分区一起写入。
