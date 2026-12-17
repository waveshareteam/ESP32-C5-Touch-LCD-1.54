# C5 Factory Desktop and XiaoZhi

[English](README.md) | [简体中文](README_ZH.md)

Use ESP-IDF v5.5.5 from the factory project directory. When switching from an older project, use a fresh build directory so that the bootloader includes the `factory_return` component.

```sh
idf.py -B build-dual build merge-bin
```

Flash `build-dual/merged-binary.bin` at `0x0` using the existing 16 MB Flash layout. The merged image overwrites NVS, so you may need to configure Wi-Fi again. Use `idf.py -B build-dual flash` for segmented flashing to retain NVS.

The board starts on the factory desktop. Open AIChats to reboot into XiaoZhi. Double-press BOOT to return to the factory desktop, or use the hardware reset button or power cycle the board.

| XiaoZhi button | Single press | Double press | Triple press | Long press |
| --- | --- | --- | --- | --- |
| PWR (EXIO4, active high) | Toggle conversation | Toggle display off or on at 50% brightness | Enter Wi-Fi setup | AXP2101 power-off after 4 seconds |
| KEY (EXIO5, active low) | Increase volume by 10 | — | — | Set maximum volume |
| BOOT (GPIO28, active low) | Decrease volume by 10 | Return to the factory desktop | — | Mute |

| Contents | Offset | Partition size |
| --- | --- | --- |
| Factory app | `0x20000` | `0x650000` |
| XiaoZhi `ota_0` | `0x670000` | `0x400000` |
| XiaoZhi assets | `0xA70000` | `0x450000` |
| Factory music storage | `0xEC0000` | `0x100000` |

The two files in `firmware/` come from the Chinese XiaoZhi build for this board. Replace both `xiaozhi.bin` and `generated_assets.bin` from the same version, rebuild, and flash the complete image. This layout provides one XiaoZhi application partition. Flashing the standalone merged XiaoZhi image overwrites the factory bootloader and partition table.
