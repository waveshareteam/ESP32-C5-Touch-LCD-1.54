#include "photo_init.h"
#include "esp_jpeg_dec.h"
#include "esp_heap_caps.h"
#include <stdio.h>
#include <string.h>

static lv_obj_t *root, *viewer, *image, *status;
static generic_file_list_t *files;
static int current;
static uint8_t *pixels;
static lv_image_dsc_t descriptor;

static bool show_photo(int index)
{
    if (!files || !files->count) return false;
    current = (index + files->count) % files->count;
    lv_obj_remove_flag(viewer, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(image, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(status, "Loading...");
    lv_obj_remove_flag(status, LV_OBJ_FLAG_HIDDEN);
    // Release the previous decoded photo before allocating the next one.
    lv_image_set_src(image, NULL);
    heap_caps_free(pixels); pixels = NULL;
    bool ok = false;
    uint8_t *input = NULL, *output = NULL;
    jpeg_dec_handle_t decoder = NULL;
    FILE *fp = fopen(files->list[current], "rb");
    if (!fp) { lv_label_set_text(status, "Cannot open photo"); return false; }
    if (fseek(fp, 0, SEEK_END) != 0) goto done;
    long length = ftell(fp);
    if (length <= 0 || length > 2 * 1024 * 1024) goto done;
    rewind(fp);
    input = heap_caps_aligned_alloc(16, length, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!input || fread(input, 1, length, fp) != (size_t)length) goto done;
    jpeg_dec_config_t cfg = DEFAULT_JPEG_DEC_CONFIG();
    cfg.output_type = JPEG_PIXEL_FORMAT_RGB565_LE;
    if (jpeg_dec_open(&cfg, &decoder) != JPEG_ERR_OK) goto done;
    jpeg_dec_io_t io = {.inbuf = input, .inbuf_len = length};
    jpeg_dec_header_info_t info;
    int bytes = 0;
    if (jpeg_dec_parse_header(decoder, &io, &info) != JPEG_ERR_OK ||
        !info.width || !info.height || info.width > 1024 || info.height > 1024 ||
        jpeg_dec_get_outbuf_len(decoder, &bytes) != JPEG_ERR_OK ||
        bytes <= 0 || bytes > 1024 * 1024 * 2) goto done;
    output = heap_caps_aligned_alloc(16, bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!output) goto done;
    io.outbuf = output;
    io.out_size = bytes;
    if (jpeg_dec_process(decoder, &io) != JPEG_ERR_OK) goto done;
    memset(&descriptor, 0, sizeof(descriptor));
    descriptor.header.magic = LV_IMAGE_HEADER_MAGIC;
    descriptor.header.cf = LV_COLOR_FORMAT_RGB565;
    descriptor.header.w = info.width;
    descriptor.header.h = info.height;
    descriptor.header.stride = info.width * 2;
    descriptor.data_size = bytes;
    descriptor.data = output;
    pixels = output; output = NULL;
    lv_image_set_src(image, &descriptor);
    uint32_t scale = 240 * 256 / info.width;
    uint32_t scale_y = 240 * 256 / info.height;
    if (scale > scale_y) scale = scale_y;
    if (scale > 256) scale = 256;
    lv_image_set_scale(image, scale);
    lv_obj_center(image);
    lv_obj_remove_flag(image, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(status, LV_OBJ_FLAG_HIDDEN);
    ok = true;
done:
    fclose(fp);
    if (decoder) jpeg_dec_close(decoder);
    heap_caps_free(input);
    heap_caps_free(output);
    if (!ok) lv_label_set_text(status, "Cannot decode photo.\nUse baseline JPG\nmax 1024x1024, 2 MB.");
    return ok;
}

bool photo_back_to_list(void)
{
    if (!viewer || lv_obj_has_flag(viewer, LV_OBJ_FLAG_HIDDEN)) return false;
    lv_obj_add_flag(viewer, LV_OBJ_FLAG_HIDDEN);
    lv_image_set_src(image, NULL);
    heap_caps_free(pixels); pixels = NULL;
    return true;
}

static void select_cb(lv_event_t *e) { show_photo((int)(intptr_t)lv_event_get_user_data(e)); }
static void gesture_cb(lv_event_t *e)
{
    lv_indev_t *indev = lv_indev_active();
    if (!indev) return;
    lv_dir_t dir = lv_indev_get_gesture_dir(indev);
    if (dir == LV_DIR_LEFT) show_photo(current + 1);
    else if (dir == LV_DIR_RIGHT) show_photo(current - 1);
    else if (dir == LV_DIR_TOP) photo_back_to_list();
    lv_indev_wait_release(indev);
}

void init_photo_ui_screen(lv_obj_t *parent, generic_file_list_t *file_list)
{
    files = file_list;
    root = lv_obj_create(parent);
    lv_obj_remove_style_all(root);
    lv_obj_set_size(root, 240, 240);
    lv_obj_set_style_bg_color(root, lv_color_hex(0xf8f9fa), 0);
    lv_obj_set_style_bg_opa(root, LV_OPA_COVER, 0);
    lv_obj_t *title = lv_label_create(root);
    lv_label_set_text(title, "Photos");
    lv_obj_set_style_text_color(title, lv_color_black(), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);
    lv_obj_t *list = lv_list_create(root);
    lv_obj_set_size(list, 232, 200);
    lv_obj_align(list, LV_ALIGN_BOTTOM_MID, 0, -2);
    for (int i = 0; i < files->count; ++i) {
        const char *name = strrchr(files->list[i], '/');
        lv_obj_t *btn = lv_list_add_button(list, LV_SYMBOL_IMAGE, name ? name + 1 : files->list[i]);
        lv_obj_set_height(btn, 42);
        lv_obj_add_event_cb(btn, select_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    }
    if (!files->count) lv_list_add_text(list, "No photos.\nSD: /photo/*.jpg, *.jpeg");
    viewer = lv_obj_create(root);
    lv_obj_remove_style_all(viewer);
    lv_obj_set_size(viewer, 240, 240);
    lv_obj_set_style_bg_color(viewer, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(viewer, LV_OPA_COVER, 0);
    lv_obj_add_flag(viewer, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(viewer, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_add_event_cb(viewer, gesture_cb, LV_EVENT_GESTURE, NULL);
    image = lv_image_create(viewer);
    status = lv_label_create(viewer);
    lv_obj_set_style_text_color(status, lv_color_white(), 0);
    lv_obj_set_width(status, 224);
    lv_obj_set_style_text_align(status, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(status);

}

void deinit_photo_player(void)
{
    if (root) lv_obj_delete(root);
    root = viewer = image = status = NULL;
    heap_caps_free(pixels); pixels = NULL;
    files = NULL;
}
