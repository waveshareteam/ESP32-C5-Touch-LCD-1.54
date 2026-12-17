# 04_bmi270

[English](README.md) | [简体中文](README_ZH.md)

## What It Does

Read acceleration and angular velocity from the BMI270.

## Hardware Required

- ESP32-C5-Touch-LCD-1.54 development board

## How to Run

Set the Arduino IDE sketchbook to [`examples/arduino/`](../../) and select **ESP32C5 Dev Module**. Set Flash Size to 16MB, enable PSRAM and USB CDC On Boot, and choose **16M Flash (3MB APP/9.9MB FATFS)** for Partition Scheme, as specified in [product.json](../../../../.github/product.json). Upload with the Arduino-ESP32 version listed on the repository home page and use a serial monitor at 115200 baud.

## Expected Result

The serial monitor shows acceleration and gyroscope readings that change as the board moves.

## Troubleshooting

None yet.
