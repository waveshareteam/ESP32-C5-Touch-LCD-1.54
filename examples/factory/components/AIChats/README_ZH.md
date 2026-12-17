# C5 工厂桌面与小智

[English](README.md) | [简体中文](README_ZH.md)

在工厂工程根目录使用 ESP-IDF 5.5.5 执行以下命令。首次从旧版工程升级时，请使用新的构建目录，确保引导程序包含 factory_return 组件。

```shell
idf.py -B build-dual build merge-bin
```

将 `build-dual/merged-binary.bin` 从地址 `0x0` 按现有 16 MB Flash 布局烧录。合并镜像覆盖 NVS，原有 Wi-Fi 等设置可能需要重新配置。也可以通过 `idf.py -B build-dual flash` 按分区烧录，保留原 NVS。

开机默认进入工厂桌面。点击 AIChats 后重启进入小智。双击 BOOT 切回工厂分区并重启。也可以按板载硬件复位键或断电重新上电返回桌面。

| 小智按键 | 单击 | 双击 | 三击 | 长按 |
| --- | --- | --- | --- | --- |
| PWR（EXIO4，高电平有效） | 切换对话 | 熄屏或亮屏至 50% | 进入 Wi-Fi 配网 | AXP2101 硬件关机，4 秒 |
| KEY（EXIO5，低电平有效） | 音量加 10 | — | — | 最大音量 |
| BOOT（GPIO28，低电平有效） | 音量减 10 | 返回工厂桌面 | — | 静音 |

| 内容 | 地址 | 分区大小 |
| --- | --- | --- |
| 工厂程序 | 0x20000 | 0x650000 |
| 小智 ota_0 | 0x670000 | 0x400000 |
| 小智 assets | 0xA70000 | 0x450000 |
| 工厂音乐 storage | 0xEC0000 | 0x100000 |

`firmware/` 中的两个文件来自 ESP32-C5-Touch-LCD-1.54 中文小智构建。更新时应同时替换同一版本的 `xiaozhi.bin` 和 `generated_assets.bin`，重新构建并完整烧录。此布局只给小智保留一个应用分区，没有第二个小智 OTA 槽。单独烧录小智独立版合并镜像会覆盖工厂启动程序和分区表。
