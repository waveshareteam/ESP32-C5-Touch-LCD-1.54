# Firmware

[English](README.md) | [简体中文](README_ZH.md)

| File | Purpose |
| --- | --- |
| [ESP32-C5-Touch-LCD-1.54_FactoryOnly_20261214.bin](ESP32-C5-Touch-LCD-1.54_FactoryOnly_20261214.bin) | Restore the factory desktop, including the XiaoZhi app and bundled resources. |

Flash the merged image at `0x0`. Replace `<PORT>` with your board's serial port. The image overwrites NVS, including saved Wi-Fi settings.

```bash
python -m pip install esptool
python -m esptool --chip esp32c5 --port <PORT> write-flash 0x0 ESP32-C5-Touch-LCD-1.54_FactoryOnly_20261214.bin
```

The factory firmware source is in [`examples/factory/`](../examples/factory/).
