#include "video_init.h"
#include "avi_player.h"
#include "esp_jpeg_dec.h"
#include "esp_lv_adapter.h"
#include "esp_heap_caps.h"
#include "video_frame_blit.h"
#include <stdatomic.h>
#include <string.h>
#include <stdlib.h>

#define VIDEO_W 240
#define VIDEO_H 240
static avi_player_handle_t player;
static jpeg_dec_handle_t jpeg;
static uint16_t *frame;
static uint16_t *dma_buffer;
static lv_display_t *display;
static lv_obj_t *root, *list, *overlay, *message;
static lv_timer_t *timer;
static atomic_bool playing;
enum { VIDEO_OK, VIDEO_ERROR_FORMAT, VIDEO_ERROR_TRANSFER };
static atomic_int failed;
static bool ui_playing;

static void video_cb(frame_data_t *data, void *arg)
{
    if (!atomic_load(&playing) || atomic_load(&failed) || !data || !data->data) return;
    if (data->video_info.frame_format != FORMAT_MJEPG) {
        atomic_store(&failed, VIDEO_ERROR_FORMAT);
        return;
    }
    jpeg_dec_io_t io = { .inbuf = data->data, .inbuf_len = data->data_bytes,
                         .outbuf = (uint8_t *)frame };
    jpeg_dec_header_info_t info;
    int size = 0;
    if (jpeg_dec_parse_header(jpeg, &io, &info) != JPEG_ERR_OK ||
        info.width > VIDEO_W || info.height > VIDEO_H ||
        jpeg_dec_get_outbuf_len(jpeg, &size) != JPEG_ERR_OK ||
        size <= 0 || size > VIDEO_W * VIDEO_H * 2 ||
        jpeg_dec_process(jpeg, &io) != JPEG_ERR_OK) {
        atomic_store(&failed, VIDEO_ERROR_FORMAT);
        return;
    }
    esp_err_t err = video_blit_frame(display, frame, info.width, info.height,
                                     dma_buffer, VIDEO_DMA_BUFFER_BYTES);
    if (err != ESP_OK) {
        ESP_LOGE("VideoPlayer", "Frame transfer failed: %s", esp_err_to_name(err));
        atomic_store(&failed, VIDEO_ERROR_TRANSFER);
    }
}

static void done_cb(void *arg)
{
    /* No LVGL calls here: close() can wait for this task while holding the GUI lock. */
    atomic_store(&playing, false);
}

void video_player_stop(void)
{
    if (!player) return;
    /* A start request may still be waiting in the AVI task's event group. */
    for (int i = 0; atomic_load(&playing) && i < 100; ++i) {
        avi_player_play_stop(player);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

static void restore_list(void)
{
    esp_lv_adapter_set_dummy_draw(display, false);
    lv_obj_add_flag(overlay, LV_OBJ_FLAG_HIDDEN);
    lv_obj_invalidate(root);
    ui_playing = false;
}

static void poll_cb(lv_timer_t *t)
{
    if (!ui_playing) return;
    if (atomic_load(&failed)) video_player_stop();
    if (!atomic_load(&playing)) {
        restore_list();
        if (atomic_load(&failed))
            lv_label_set_text(message, atomic_load(&failed) == VIDEO_ERROR_TRANSFER
                              ? "Display transfer failed" : "Use MJPEG AVI, max 240x240");
    }
}

esp_err_t video_player_start(lv_display_t *disp)
{
    if (player) return ESP_OK;
    display = disp;
    // Keep decoded pixels in PSRAM; reserve only 3,840 bytes of internal SRAM
    // for SPI DMA, instead of asking the driver to bounce an entire frame.
    dma_buffer = heap_caps_aligned_alloc(64, VIDEO_DMA_BUFFER_BYTES,
                                        MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    if (!dma_buffer) return ESP_ERR_NO_MEM;
    frame = heap_caps_aligned_alloc(16, VIDEO_W * VIDEO_H * 2,
                                   MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!frame) {
        heap_caps_free(dma_buffer); dma_buffer = NULL;
        return ESP_ERR_NO_MEM;
    }
    jpeg_dec_config_t jc = DEFAULT_JPEG_DEC_CONFIG();
    jc.output_type = JPEG_PIXEL_FORMAT_RGB565_BE;
    if (jpeg_dec_open(&jc, &jpeg) != JPEG_ERR_OK) {
        heap_caps_free(frame); frame = NULL;
        heap_caps_free(dma_buffer); dma_buffer = NULL;
        return ESP_FAIL;
    }
    avi_player_config_t cfg = {
        .buffer_size = 256 * 1024,
        .video_cb = video_cb,
        .avi_play_end_cb = done_cb,
        .priority = 4, .coreID = 0, .stack_size = 12 * 1024,
        .stack_in_psram = true,
    };
    esp_err_t err = avi_player_init(cfg, &player);
    if (err != ESP_OK) {
        jpeg_dec_close(jpeg); jpeg = NULL;
        heap_caps_free(frame); frame = NULL;
        heap_caps_free(dma_buffer); dma_buffer = NULL;
    }
    return err;
}

esp_err_t video_player_play_path(const char *path)
{
    if (!player || !path || atomic_load(&playing)) return ESP_ERR_INVALID_STATE;
    lv_obj_remove_flag(overlay, LV_OBJ_FLAG_HIDDEN);
    esp_lv_adapter_refresh_now(display);
    esp_err_t err = esp_lv_adapter_set_dummy_draw(display, true);
    if (err != ESP_OK) { restore_list(); return err; }
    atomic_store(&failed, false);
    atomic_store(&playing, true);
    ui_playing = true;
    err = avi_player_play_from_file(player, path);
    if (err != ESP_OK) {
        atomic_store(&playing, false);
        restore_list();
        lv_label_set_text(message, "Cannot open video");
    }
    return err;
}

static void select_cb(lv_event_t *e)
{
    const char *path = lv_list_get_button_text(list, lv_event_get_target(e));
    video_player_play_path(path);
}
static void stop_cb(lv_event_t *e) { video_player_stop(); }

void init_video_ui_screen(lv_obj_t *parent, generic_file_list_t *files)
{
    root = lv_obj_create(parent);
    lv_obj_set_size(root, 240, 240);
    lv_obj_center(root);
    lv_obj_set_style_pad_all(root, 0, 0);
    lv_obj_set_style_border_width(root, 0, 0);
    lv_obj_remove_flag(root, LV_OBJ_FLAG_SCROLLABLE);
    message = lv_label_create(root);
    lv_label_set_text(message, "Video (tap picture to stop)");
    lv_obj_set_width(message, 228);
    lv_obj_align(message, LV_ALIGN_TOP_MID, 0, 6);
    list = lv_list_create(root);
    lv_obj_set_size(list, 232, 192);
    lv_obj_align(list, LV_ALIGN_BOTTOM_MID, 0, -2);
    for (int i = 0; i < files->count; ++i) {
        lv_obj_t *btn = lv_list_add_button(list, LV_SYMBOL_VIDEO, files->list[i]);
        lv_obj_add_event_cb(btn, select_cb, LV_EVENT_CLICKED, NULL);
    }
    if (!files->count) lv_list_add_text(list, "No AVI files.\nSD: /video/*.avi");
    overlay = lv_obj_create(root);
    lv_obj_remove_style_all(overlay);
    lv_obj_set_size(overlay, 240, 240);
    lv_obj_set_style_bg_color(overlay, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(overlay, LV_OPA_COVER, 0);
    lv_obj_add_flag(overlay, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(overlay, stop_cb, LV_EVENT_CLICKED, NULL);
    timer = lv_timer_create(poll_cb, 50, NULL);
}

void video_player_shutdown(void)
{
    if (timer) { lv_timer_delete(timer); timer = NULL; }
    video_player_stop();
    if (player) {
        if (avi_player_deinit(player) != ESP_OK) return;
        player = NULL;
    }
    atomic_store(&playing, false);
    if (display) esp_lv_adapter_set_dummy_draw(display, false);
    if (jpeg) { jpeg_dec_close(jpeg); jpeg = NULL; }
    if (frame) { heap_caps_free(frame); frame = NULL; }
    if (dma_buffer) { heap_caps_free(dma_buffer); dma_buffer = NULL; }
    if (root) lv_obj_delete(root);
    root = list = overlay = message = NULL;
    ui_playing = false;
}
