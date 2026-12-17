/*
 * SPDX-FileCopyrightText: 2023-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "EBook.hpp"
#include "ebook_pagination.hpp"
#include "lvgl.h"
#include "esp_brookesia.hpp"
#include "esp_lib_utils.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>
#include <inttypes.h>
#include <vector>
#include "esp_heap_caps.h"

LV_FONT_DECLARE(font);

#define BOOK_FILE_PATH      "/sdcard/example.txt"
#define LINE_SPACING        3    // 行间距

#define PROBE_BUF_SIZE      (1024 * 4)

LV_IMG_DECLARE(ebook);

static const char *TAG = "TXT";

generic_file_list_t txt_files;
static generic_file_list_t *txt_file_list = NULL;

// 全局样式对象声明
static lv_style_t style_list;
static lv_style_t style_list_btn;
static lv_style_t style_list_text;
static lv_style_t style_list_btn_pressed;
static lv_style_t style_list_btn_hover;
static lv_style_t style_back_btn;
static lv_style_t style_back_btn_pressed;

static lv_obj_t *txt_screen = NULL;
static lv_obj_t *list1 = NULL;
static int32_t current_txt_idx = 0;
static lv_obj_t *txt_play_bg = NULL;

static void event_handler(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * obj = static_cast<lv_obj_t *>(lv_event_get_target(e));
    if(code == LV_EVENT_CLICKED) {
        current_txt_idx = (int32_t)lv_obj_get_index(obj);
        LV_UNUSED(obj);
        ESP_LOGI(TAG,"index = %ld,txt PATH: %s",current_txt_idx, lv_list_get_button_text(list1, obj));

        auto ebook_app = esp_brookesia::apps::EBook::requestInstance();
        if (ebook_app != nullptr) {
            ebook_app->open_txt_files(lv_list_get_button_text(list1, obj));
        }

        lv_obj_add_flag(txt_screen, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(txt_play_bg, LV_OBJ_FLAG_HIDDEN);
    }
}

void init_txt_ui_screen(lv_obj_t *parent,generic_file_list_t *file_list)
{
    
    // ===================== 初始化样式对象 =====================
    static bool styles_ready = false;
    if (!styles_ready) {
    styles_ready = true;
    lv_style_init(&style_list);
    lv_style_init(&style_list_btn);
    lv_style_init(&style_list_text);
    lv_style_init(&style_list_btn_pressed);
    lv_style_init(&style_list_btn_hover);
    lv_style_init(&style_back_btn);
    lv_style_init(&style_back_btn_pressed);

    // ===================== 列表容器样式（浅色主容器） =====================
    lv_style_set_pad_all(&style_list, 8);          
    lv_style_set_pad_row(&style_list, 4);          
    lv_style_set_border_width(&style_list, 0);
    lv_style_set_radius(&style_list, 12);          
    lv_style_set_bg_color(&style_list, lv_color_hex(0xF8F9FA));  
    lv_style_set_bg_opa(&style_list, LV_OPA_COVER);
    lv_style_set_shadow_width(&style_list, 2);     
    lv_style_set_shadow_color(&style_list, lv_color_hex(0x000000));
    lv_style_set_shadow_opa(&style_list, LV_OPA_10);
    lv_style_set_shadow_offset_y(&style_list, 2);

    // ===================== 列表按钮默认样式（白底按钮） =====================
    lv_style_set_height(&style_list_btn, 45);      
    lv_style_set_pad_left(&style_list_btn, 10);    
    lv_style_set_pad_right(&style_list_btn, 10);   
    lv_style_set_border_width(&style_list_btn, 0);
    lv_style_set_radius(&style_list_btn, 8);       
    lv_style_set_bg_color(&style_list_btn, lv_color_hex(0xFFFFFF));  
    lv_style_set_text_font(&style_list_btn, &lv_font_montserrat_18);
    lv_style_set_text_color(&style_list_btn, lv_color_hex(0x333333));  
    // 底部分隔线样式
    lv_style_set_border_width(&style_list_btn, 1);
    lv_style_set_border_side(&style_list_btn, LV_BORDER_SIDE_BOTTOM);
    lv_style_set_border_color(&style_list_btn, lv_color_hex(0xE5E7EB));  

    // ===================== 分类文本样式（浅灰标题） =====================
    lv_style_set_text_font(&style_list_text, &lv_font_montserrat_18);
    lv_style_set_text_color(&style_list_text, lv_color_hex(0x6C757D));  
    lv_style_set_bg_color(&style_list_text, lv_color_hex(0xF8F9FA));    
    lv_style_set_bg_opa(&style_list_text, LV_OPA_COVER);
    lv_style_set_pad_all(&style_list_text, 10);
    lv_style_set_pad_bottom(&style_list_text, 5);

    // ===================== 按钮按下样式（淡蓝反馈） =====================
    lv_style_set_bg_color(&style_list_btn_pressed, lv_color_hex(0xEFF6FF));  
    lv_style_set_text_color(&style_list_btn_pressed, lv_color_hex(0x0D6EFD));  
    lv_style_set_border_color(&style_list_btn_pressed, lv_color_hex(0xE5E7EB));  

    // ===================== 按钮悬浮样式（轻微高亮） =====================
    lv_style_set_bg_color(&style_list_btn_hover, lv_color_hex(0xF9FBFF));  
    lv_style_set_text_color(&style_list_btn_hover, lv_color_hex(0x333333));

    // ===================== 返回按钮样式 =====================
    lv_style_set_size(&style_back_btn, 40, 40);                // 圆形按钮尺寸
    lv_style_set_radius(&style_back_btn, 20);                  // 圆形圆角
    lv_style_set_bg_color(&style_back_btn, lv_color_hex(0xFFFFFF));  // 白色背景
    lv_style_set_border_width(&style_back_btn, 0);
    lv_style_set_shadow_width(&style_back_btn, 2);             // 轻微阴影
    lv_style_set_shadow_color(&style_back_btn, lv_color_hex(0x000000));
    lv_style_set_shadow_opa(&style_back_btn, LV_OPA_10);
    lv_style_set_shadow_offset_y(&style_back_btn, 2);
    lv_style_set_text_font(&style_back_btn, &lv_font_montserrat_18);  // 图标字体
    lv_style_set_text_color(&style_back_btn, lv_color_hex(0x333333));  // 深灰图标
    lv_style_set_align(&style_back_btn, LV_ALIGN_CENTER);       // 图标居中

    // ===================== 返回按钮按下样式 =====================
    lv_style_set_bg_color(&style_back_btn_pressed, lv_color_hex(0xEFF6FF));  // 淡蓝背景
    lv_style_set_text_color(&style_back_btn_pressed, lv_color_hex(0x0D6EFD));  // 蓝色图标

    }

    // ===================== 屏幕背景样式 =====================
    lv_obj_set_style_bg_color(parent, lv_color_hex(0x000000), LV_PART_MAIN);  
    lv_obj_set_style_bg_opa(parent, LV_OPA_COVER, LV_PART_MAIN);

    // ===================== 创建主屏幕容器（核心：禁止滚动） =====================

    txt_screen = lv_obj_create(parent);
    lv_obj_set_size(txt_screen, 240, 240);
    lv_obj_set_style_bg_color(txt_screen, lv_color_hex(0xFAFAFA), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(txt_screen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(txt_screen, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(txt_screen, 16, LV_PART_MAIN);
    lv_obj_set_style_shadow_width(txt_screen, 4, LV_PART_MAIN);
    lv_obj_set_style_shadow_color(txt_screen, lv_color_hex(0x000000), LV_PART_MAIN);
    lv_obj_set_style_shadow_opa(txt_screen, LV_OPA_10, LV_PART_MAIN);
    lv_obj_set_style_shadow_offset_y(txt_screen, 4, LV_PART_MAIN);
    lv_obj_center(txt_screen);
    lv_obj_set_scrollbar_mode(txt_screen, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(txt_screen, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title_label = lv_label_create(txt_screen);
    lv_label_set_text(title_label, "EBook");  
    lv_obj_set_style_text_color(title_label, lv_color_black(), 0);
    lv_obj_set_style_text_font(title_label, &lv_font_montserrat_18, 0);
    lv_obj_align(title_label, LV_ALIGN_TOP_MID, 0, 10);

    // ===================== 创建列表容器 =====================
    list1 = lv_list_create(txt_screen);
    lv_obj_add_style(list1, &style_list, LV_PART_MAIN);
    lv_obj_set_size(list1, 220, 178);  
    lv_obj_align(list1,LV_ALIGN_BOTTOM_MID,0,0);
    lv_obj_set_style_pad_top(list1, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_bottom(list1, 0, LV_PART_MAIN);

    // ===================== 添加分类和文本 =====================
    ESP_LOGE(TAG,"file_list->count=%d",file_list->count);
    for (size_t i = 0; i < file_list->count; i++)
{
    lv_obj_t *file_name = lv_list_add_button(list1, LV_SYMBOL_LIST, file_list->list[i]);
    lv_obj_add_style(file_name, &style_list_btn, LV_PART_MAIN);
    lv_obj_add_event_cb(file_name, event_handler, LV_EVENT_CLICKED, NULL);

    lv_obj_t *icon  = lv_obj_get_child(file_name, 0);
    lv_obj_t *label = lv_obj_get_child(file_name, 1);

    lv_obj_set_style_text_font(icon,  &lv_font_montserrat_18, 0);

    lv_obj_set_style_text_font(label, &font, 0);
}

    if (file_list->count == 0) {
        lv_list_add_text(list1, "No TXT files.\nSD: /fiction/*.txt");
    }
    txt_file_list = file_list;

    txt_play_bg = lv_obj_create(lv_screen_active());
    lv_obj_set_size(txt_play_bg, 240, 240);
    lv_obj_set_style_bg_color(txt_play_bg, lv_color_hex(0x000000), LV_STATE_DEFAULT); 
    lv_obj_set_style_bg_opa(txt_play_bg, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(txt_play_bg, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(txt_play_bg, 0, 0);
    lv_obj_set_style_radius(txt_play_bg, 0, 0);
    lv_obj_set_style_shadow_width(txt_play_bg, 0, LV_PART_MAIN);
    lv_obj_align(txt_play_bg, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_flag(txt_play_bg, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_scrollbar_mode(txt_play_bg, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(txt_play_bg, LV_OBJ_FLAG_SCROLLABLE);

}

namespace esp_brookesia::apps
{
    static const char *TAG = "BS:EBook";
    EBook *EBook::_instance = nullptr;

    EBook *EBook::requestInstance(bool use_status_bar, bool use_navigation_bar)
    {
        if (_instance == nullptr) {
            _instance = new EBook(use_status_bar, use_navigation_bar);
        }
        return _instance;
    }

    EBook::EBook(bool use_status_bar, bool use_navigation_bar)
        : App("EBook", &ebook, true, use_status_bar, use_navigation_bar),
          _main_cont(nullptr),
          _text_area(nullptr),
          _page_label(nullptr),
          _book_fp(nullptr), 
          _file_total_size(0),
          _current_page(1),
          _total_pages(0)
    {
    }

    EBook::~EBook()
    {
        closeBookFile();
    }

    void EBook::closeBookFile() {
        if (_book_fp) {
            fclose(_book_fp);
            _book_fp = nullptr;
            ESP_LOGI(TAG, "File closed");
        }
    }

    void EBook::open_txt_files(const char *path)
    {
        if (_main_cont != nullptr) {
            lv_obj_del(_main_cont);
            _main_cont = nullptr;
            _text_area = nullptr; 
            _page_label = nullptr;
        }

        // 关闭旧文件
        closeBookFile();
        _current_page = 1;
        _total_pages = 0;
        _page_offsets.clear();

        // Make the reader visible before laying out or measuring text.
        lv_obj_add_flag(txt_screen, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(txt_play_bg, LV_OBJ_FLAG_HIDDEN);
        _main_cont = lv_obj_create(txt_play_bg);
        lv_obj_remove_style_all(_main_cont);
        lv_obj_set_size(_main_cont, 240, 240);
        lv_obj_set_style_bg_color(_main_cont, lv_color_white(), 0);
        lv_obj_set_style_bg_opa(_main_cont, LV_OPA_COVER, 0);
        lv_obj_add_flag(_main_cont, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_remove_flag(_main_cont, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_GESTURE_BUBBLE);
        lv_obj_add_event_cb(_main_cont, gestureEventHandler, LV_EVENT_GESTURE, this);

        // A label avoids textarea cursor, editing and scrolling behavior.
        _text_area = lv_label_create(_main_cont);
        lv_obj_set_pos(_text_area, 10, 10);
        lv_obj_set_size(_text_area, 220, 192);
        lv_label_set_long_mode(_text_area, LV_LABEL_LONG_WRAP);
        lv_obj_set_style_text_font(_text_area, &font, 0);
        lv_obj_set_style_text_color(_text_area, lv_color_hex(0x242424), 0);
        lv_obj_set_style_text_line_space(_text_area, LINE_SPACING, 0);
        lv_obj_set_style_text_letter_space(_text_area, 0, 0);
        lv_label_set_text(_text_area, "Loading...");
        // Compact page-number bar leaves more vertical space for reading.
        lv_obj_t *bottom_bar = lv_obj_create(_main_cont);
        lv_obj_remove_style_all(bottom_bar);
        lv_obj_set_pos(bottom_bar, 0, 212);
        lv_obj_set_size(bottom_bar, 240, 28);
        lv_obj_set_style_bg_color(bottom_bar, lv_color_white(), 0);
        lv_obj_set_style_bg_opa(bottom_bar, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(bottom_bar, lv_color_hex(0xdddddd), 0);
        lv_obj_set_style_border_width(bottom_bar, 1, 0);
        lv_obj_remove_flag(bottom_bar, LV_OBJ_FLAG_SCROLLABLE);
        _page_label = lv_label_create(bottom_bar);
        lv_obj_set_style_text_font(_page_label, &lv_font_montserrat_18, 0);
        lv_obj_set_style_text_color(_page_label, lv_color_hex(0x242424), 0);
        lv_label_set_text(_page_label, "1");
        lv_obj_center(_page_label);
        lv_obj_update_layout(_main_cont);
        if (loadBook(path) && calculatePageUpTo(1)) {
            displayCurrentPage();
        } else {
            closeBookFile();
            lv_label_set_text(_page_label, "");
            lv_label_set_text(_text_area, "Cannot read book.\nUse a non-empty UTF-8 TXT file.");

        }
    }

    bool EBook::calculatePageUpTo(uint32_t target)
    {
        if (!_book_fp || !_text_area) return false;

        if (target < _page_offsets.size() || (!_page_offsets.empty() && _page_offsets.back() >= _file_total_size)) return true;

        lv_coord_t pad_l = lv_obj_get_style_pad_left(_text_area, LV_PART_MAIN);
        lv_coord_t pad_r = lv_obj_get_style_pad_right(_text_area, LV_PART_MAIN);
        lv_coord_t pad_t = lv_obj_get_style_pad_top(_text_area, LV_PART_MAIN);
        lv_coord_t pad_b = lv_obj_get_style_pad_bottom(_text_area, LV_PART_MAIN);
        lv_coord_t content_w = lv_obj_get_width(_text_area) - pad_l - pad_r;
        lv_coord_t content_h = lv_obj_get_height(_text_area) - pad_t - pad_b;


        if (content_w <= 0 || content_h <= 0) return false;

        char *buffer = static_cast<char *>(heap_caps_malloc(PROBE_BUF_SIZE, MALLOC_CAP_SPIRAM));
        if (!buffer) return false;
        while (_page_offsets.size() <= target && _page_offsets.back() < _file_total_size) {
            size_t start = _page_offsets.back();
            if (fseek(_book_fp, start, SEEK_SET) != 0) { free(buffer); return false; }
            size_t read = fread(buffer, 1, PROBE_BUF_SIZE, _book_fp);
            if (!read || ferror(_book_fp)) { free(buffer); return false; }
            size_t length = ebook_paging::pageBytes(buffer, read, start + read >= _file_total_size,
                [&](const char *text) {
                    lv_point_t size = {0, 0};
                    lv_text_get_size(&size, text, &font, 0, LINE_SPACING, content_w, LV_TEXT_FLAG_NONE);
                    return size.y <= content_h;
                });
            if (!length) {
                ESP_LOGE(TAG, "Cannot paginate at offset %zu (encoding or layout)", start);
                free(buffer);
                return false;
            }
            _page_offsets.push_back(start + length);
            _total_pages = _page_offsets.size() - 1;
        }
        free(buffer);
        return true;
    }

    bool EBook::loadBook(const char *path)
    {
        closeBookFile();

        _book_fp = fopen(path, "rb");
        if (!_book_fp) {
            ESP_LOGE(TAG, "fopen failed, errno: %d", errno);
            return false;
        }

        fseek(_book_fp, 0, SEEK_END);
        long size = ftell(_book_fp);
        if (size < 0) {
            fclose(_book_fp);
            _book_fp = nullptr;
            return false;
        }
        _file_total_size = size;
        if (size == 0) {
            closeBookFile();
            return false;
        }
        fseek(_book_fp, 0, SEEK_SET);

        _page_offsets.clear();
        unsigned char bom[3] = {};
        size_t bom_len = fread(bom, 1, 3, _book_fp);
        size_t first = (bom_len == 3 && bom[0] == 0xef && bom[1] == 0xbb && bom[2] == 0xbf) ? 3 : 0;
        if (first == _file_total_size) { closeBookFile(); return false; }
        _page_offsets.push_back(first);

        ESP_LOGI(TAG, "File opened, size: %zu bytes", _file_total_size);
        return true;
    }

    void EBook::displayCurrentPage()
    {
        if (!_book_fp || _page_offsets.empty()) {
            if (_text_area) lv_label_set_text(_text_area, "No book loaded.");
            return;
        }

        if (!calculatePageUpTo(_current_page)) {
            return;
        }

        if (_current_page >= _page_offsets.size()) return;

        size_t start = _page_offsets[_current_page - 1];
        size_t end = (_current_page < _page_offsets.size()) ? _page_offsets[_current_page] : _file_total_size;
        size_t len = end - start;

        if (len == 0) return;

        //读取
        char *page_buf = (char*)heap_caps_malloc(len + 1, MALLOC_CAP_SPIRAM);
        if (!page_buf) {
            ESP_LOGE(TAG, "Malloc for page failed");
            return;
        }

        fseek(_book_fp, start, SEEK_SET);
        size_t read_bytes = fread(page_buf, 1, len, _book_fp);
        page_buf[read_bytes] = '\0';

        char *dst = page_buf;
        char *src = page_buf;
        while(*src) {
            if (*src != '\r') *dst++ = *src;
            src++;
        }
        *dst = '\0';

        // 显示
        lv_label_set_text(_text_area, page_buf);
        
        // Show a + while the final page count is still unknown.
        _total_pages = _page_offsets.size() - 1;
        // 更新页码
        char buf[40];
        bool at_end = _page_offsets.back() >= _file_total_size;
        if (at_end) snprintf(buf, sizeof(buf), "%" PRIu32 " / %" PRIu32, _current_page, _total_pages);
        else snprintf(buf, sizeof(buf), "%" PRIu32, _current_page);
        lv_label_set_text(_page_label, buf);

        free(page_buf);
    }

    void EBook::showBookshelf()
    {
        closeBookFile();
        lv_obj_add_flag(txt_play_bg, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(txt_screen, LV_OBJ_FLAG_HIDDEN);
    }

    void EBook::turnPage(int direction)
    {
        if (!_book_fp) return;
        if (direction > 0) {
            if (!calculatePageUpTo(_current_page + 1)) {
                lv_label_set_text(_text_area, "Cannot read page.\nCheck UTF-8 encoding / SD card.");
                return;
            }
            if (_current_page + 1 < _page_offsets.size()) ++_current_page;
        } else if (_current_page > 1) --_current_page;
        displayCurrentPage();
    }

    void EBook::gestureEventHandler(lv_event_t *e)
    {
        auto *self = static_cast<EBook *>(lv_event_get_user_data(e));
        lv_indev_t *indev = lv_indev_active();
        if (!self || !indev || !self->_book_fp) return;
        lv_dir_t dir = lv_indev_get_gesture_dir(indev);
        if (dir == LV_DIR_LEFT) self->turnPage(1);
        else if (dir == LV_DIR_RIGHT) self->turnPage(-1);
        else if (dir == LV_DIR_TOP) self->showBookshelf();
        lv_indev_wait_release(indev);
    }

    bool EBook::run(void)
    {
        ESP_UTILS_LOGD("Run");
        
        if (!bsp_sdcard_get_handle()) {
            esp_err_t mount_err = bsp_sdcard_mount();
            if (mount_err != ESP_OK) ESP_LOGW(TAG, "SD mount failed: %s", esp_err_to_name(mount_err));
        }
        txt_files = {};
        esp_err_t err = get_file_list_by_ext(BSP_SD_MOUNT_POINT "/fiction",".txt",&txt_files);
        if (err == ESP_OK) {
            for (int i = 0; i < txt_files.count; i++) {
                printf("TXT[%d]: %s\n", i, txt_files.list[i]);
            }
        }
        init_txt_ui_screen(lv_screen_active(),&txt_files);


        return true;
    }

    bool EBook::close(void)
    {
        ESP_UTILS_LOGD("Close");
        closeBookFile(); // 关闭文件
        if (_main_cont) {
            lv_obj_del(_main_cont);
            _main_cont = nullptr;
            _text_area = nullptr;
            _page_label = nullptr;
        }
        if (txt_play_bg) lv_obj_delete(txt_play_bg);
        if (txt_screen) lv_obj_delete(txt_screen);
        txt_play_bg = txt_screen = list1 = nullptr;
        for (int i = 0; i < txt_files.count; ++i) free(txt_files.list[i]);
        free(txt_files.list);
        txt_files = {};
        txt_file_list = nullptr;
        _page_offsets.clear();
        return true;
    }

    bool EBook::back(void) {
        ESP_UTILS_LOGD("Back");
        if (txt_play_bg && !lv_obj_has_flag(txt_play_bg, LV_OBJ_FLAG_HIDDEN)) {
            showBookshelf();
            return true;
        }
        ESP_UTILS_CHECK_FALSE_RETURN(notifyCoreClosed(), false, "Notify core closed failed");
        return true;
    }
    bool EBook::init() { return true; }
    bool EBook::deinit() { return true; }
    bool EBook::pause() { return true; }
    bool EBook::resume() { return true; }

} // namespace esp_brookesia::apps