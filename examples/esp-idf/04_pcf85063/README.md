# 04_pcf85063

[English](README.md) | [简体中文](README_ZH.md)

## What It Does

Read the date and time from the PCF85063A RTC.

## Hardware Required

- ESP32-C5-Touch-LCD-1.54 development board

## How to Run

```bash
idf.py set-target esp32c5 build flash monitor
```

## Expected Result

The serial monitor prints the RTC time once a second.

## Troubleshooting

This example reads the RTC without setting the time.
