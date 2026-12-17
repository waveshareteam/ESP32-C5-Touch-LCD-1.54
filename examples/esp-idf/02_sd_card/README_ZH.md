# 02_sd_card

[English](README.md) | [简体中文](README_ZH.md)

## 功能

通过 SPI 挂载 TF 卡并读回测试文件。

## 硬件需求

- ESP32-C5-Touch-LCD-1.54 开发板
- FAT 格式的 TF 卡

## 怎么运行

```bash
idf.py set-target esp32c5 build flash monitor
```

## 预期现象

串口监视器显示卡信息、写入结果和 `tf_test.txt` 的内容。

## 常见问题

若挂载失败，请检查 TF 卡的插入和 FAT 格式。示例不会自动格式化卡。
