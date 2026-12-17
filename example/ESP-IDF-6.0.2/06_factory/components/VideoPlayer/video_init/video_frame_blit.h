#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "esp_lv_adapter.h"

#define VIDEO_FRAME_MAX_WIDTH 240
#define VIDEO_FRAME_MAX_HEIGHT 240
#define VIDEO_DMA_ROWS 8
#define VIDEO_DMA_BUFFER_BYTES (VIDEO_FRAME_MAX_WIDTH * VIDEO_DMA_ROWS * sizeof(uint16_t))

// The caller owns an internal DMA-capable staging buffer. Waiting for each
// transfer is required before reusing it for the next strip.
static inline esp_err_t video_blit_frame(lv_display_t *display, const uint16_t *frame,
                                        int width, int height, uint16_t *dma_buffer,
                                        size_t dma_bytes)
{
    if (!display || !frame || !dma_buffer || width <= 0 || height <= 0 ||
        width > VIDEO_FRAME_MAX_WIDTH || height > VIDEO_FRAME_MAX_HEIGHT)
        return ESP_ERR_INVALID_ARG;
    const size_t row_bytes = (size_t)width * sizeof(uint16_t);
    const size_t rows_per_strip = dma_bytes / row_bytes;
    if (!rows_per_strip) return ESP_ERR_INVALID_ARG;
    const int x = (VIDEO_FRAME_MAX_WIDTH - width) / 2;
    const int y = (VIDEO_FRAME_MAX_HEIGHT - height) / 2;
    for (int row = 0; row < height;) {
        size_t rows = (size_t)(height - row);
        if (rows > rows_per_strip) rows = rows_per_strip;
        memcpy(dma_buffer, frame + (size_t)row * width, rows * row_bytes);
        esp_err_t err = esp_lv_adapter_dummy_draw_blit(display, x, y + row,
                            x + width, y + row + rows, dma_buffer, true);
        if (err != ESP_OK) return err;
        row += rows;
    }
    return ESP_OK;
}
