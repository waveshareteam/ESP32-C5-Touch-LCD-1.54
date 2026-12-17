# Factory Project

[English](README.md) | [简体中文](README_ZH.md)

## What It Does

Starts the factory desktop with a Music app, an [AIChats launcher](components/AIChats/README.md), and [microSD media apps](APP_MEDIA_README.md).

## Hardware Required

ESP32-C5-Touch-LCD-1.54 development board. AIChats requires Wi-Fi.

## How to Run

Use ESP-IDF `v5.5.5` and run the following from this directory.

```bash
idf.py set-target esp32c5 build flash monitor
```

## Expected Result

The board boots to the factory desktop. Open AIChats to reboot into XiaoZhi, then double-press BOOT in XiaoZhi to return.

## Troubleshooting

Flash the entire project to keep the applications and resources in sync. Use both XiaoZhi build inputs from the same version.
