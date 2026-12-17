# 02_sd_card

[English](README.md) | [简体中文](README_ZH.md)

## What It Does

Mount a microSD card over SPI and read back a test file.

## Hardware Required

- ESP32-C5-Touch-LCD-1.54 development board
- FAT-formatted microSD card

## How to Run

```bash
idf.py set-target esp32c5 build flash monitor
```

## Expected Result

The serial monitor shows card details, the write result, and the contents of `tf_test.txt`.

## Troubleshooting

If mounting fails, check that the card is inserted and formatted as FAT. The example does not format it automatically.
