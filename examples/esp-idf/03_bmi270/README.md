# 03_bmi270

[English](README.md) | [简体中文](README_ZH.md)

## What It Does

Read acceleration and angular velocity from the BMI270.

## Hardware Required

- ESP32-C5-Touch-LCD-1.54 development board

## How to Run

```bash
idf.py set-target esp32c5 build flash monitor
```

## Expected Result

The serial monitor shows three-axis acceleration and gyroscope readings. They change when the board moves.

## Troubleshooting

None yet.
