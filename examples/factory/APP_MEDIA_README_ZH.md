# 小说、视频与相册

[English](APP_MEDIA_README.md) | [简体中文](APP_MEDIA_README_ZH.md)

将媒体放到 TF 卡根目录下对应的文件夹。插卡后重新打开应用即可扫描文件。

| 应用 | 目录 | 支持的文件 |
| --- | --- | --- |
| 小说 | `fiction/` | UTF-8 `.txt`，可带 BOM |
| 视频 | `video/` | MJPEG `.avi`，最大 240 × 240，无音频 |
| 相册 | `photo/` | 基线 `.jpg` 或 `.jpeg`，最大 1024 × 1024，文件不超过 2 MB |

小说阅读时左右滑动翻页，上滑返回书架。相册中左右滑动循环切换图片，上滑或使用系统返回操作回到列表。相册暂不支持 PNG 和 EXIF 自动旋转。

点击视频开始播放，再点击画面可停止并返回列表。转换时建议先使用 10 fps：

```sh
ffmpeg -i input.mp4 -an -vf "scale=240:240:force_original_aspect_ratio=decrease,pad=240:240:(ow-iw)/2:(oh-ih)/2,fps=10" -c:v mjpeg -q:v 6 -pix_fmt yuvj420p output.avi
```
