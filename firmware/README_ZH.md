# 固件

[English](README.md) | [简体中文](README_ZH.md)

| 文件 | 用途 |
| --- | --- |
| [ESP32-C5-Touch-LCD-1.54_FactoryOnly_20261214.bin](ESP32-C5-Touch-LCD-1.54_FactoryOnly_20261214.bin) | 恢复出厂桌面，包括小智应用和随附资源。 |

从 `0x0` 烧录合并镜像。请将 `<PORT>` 替换为开发板的串口。烧录会覆盖 NVS，包括已保存的 Wi-Fi 设置。

```bash
python -m pip install esptool
python -m esptool --chip esp32c5 --port <PORT> write-flash 0x0 ESP32-C5-Touch-LCD-1.54_FactoryOnly_20261214.bin
```

出厂固件源码见 [`examples/factory/`](../examples/factory/README_ZH.md)。
