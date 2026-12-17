# 05_mp3_play

[English](README.md) | [简体中文](README_ZH.md)

## What It Does

Play the MP3 tracks bundled with the example from SPIFFS.

## Hardware Required

- ESP32-C5-Touch-LCD-1.54 development board
- Speaker connected to the board’s speaker output

## How to Run

```bash
idf.py set-target esp32c5 build flash monitor
```

## Expected Result

Open the Music app on the LCD and select a track to start playback.

## Troubleshooting

Flash the entire project so that the SPIFFS music partition is written as well.
