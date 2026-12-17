# EBook, VideoPlayer, and Photos

[English](APP_MEDIA_README.md) | [简体中文](APP_MEDIA_README_ZH.md)

Put the media in the directories below at the root of a microSD card. Reopen the app after inserting the card to rescan it.

| App | Directory | Supported files |
| --- | --- | --- |
| EBook | `fiction/` | UTF-8 `.txt`, with or without a BOM |
| VideoPlayer | `video/` | MJPEG `.avi`, up to 240 × 240, without audio |
| Photos | `photo/` | Baseline `.jpg` or `.jpeg`, up to 1024 × 1024 and 2 MB |

In EBook, swipe left or right to turn pages and up to return to the bookshelf. Photos uses left and right to cycle through the images, and up or the system Back action to return to the list. Photos does not support PNG or EXIF auto-rotation.

Tap a video to play it, then tap the picture to stop and return to the list. For conversion, start with 10 fps:

```sh
ffmpeg -i input.mp4 -an -vf "scale=240:240:force_original_aspect_ratio=decrease,pad=240:240:(ow-iw)/2:(oh-ih)/2,fps=10" -c:v mjpeg -q:v 6 -pix_fmt yuvj420p output.avi
```
