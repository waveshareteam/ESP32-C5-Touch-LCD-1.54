/*
 * SPDX-FileCopyrightText: 2023-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#pragma once

#include "systems/phone/esp_brookesia_phone_app.hpp"
#include "bsp/esp-bsp.h"
#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include <stdio.h> // 引入 FILE 定义

namespace esp_brookesia::apps {

class EBook : public systems::phone::App {
public:
    static EBook *requestInstance(bool use_status_bar = false, bool use_navigation_bar = false);
    ~EBook();
    static EBook* getInstance() { return _instance; }
    void open_txt_files(const char *path);

protected:
    EBook(bool use_status_bar, bool use_navigation_bar);

    bool run(void) override;
    bool back(void) override;
    bool close(void) override;
    bool init(void) override;
    bool deinit(void) override;
    bool pause(void) override;
    bool resume(void) override;

private:
    static EBook *_instance;

    // LVGL UI objects
    lv_obj_t *_main_cont;
    lv_obj_t *_text_area;
    lv_obj_t *_page_label;
    // --- 流式读取新成员变量 ---
    FILE     *_book_fp;         // 文件句柄 (保持打开)
    size_t    _file_total_size; // 文件总大小
    uint32_t  _current_page;    // 当前页码
    uint32_t  _total_pages;     // 总页数 (已计算的)
    
    // 分页索引表 (惰性填充)
    std::vector<size_t> _page_offsets; 

    // --- 核心私有函数 ---
    bool loadBook(const char *path);           // 打开文件
    void displayCurrentPage();                  // 显示当前页
    bool calculatePageUpTo(uint32_t target);   // 惰性计算分页直到目标页
    void showBookshelf();
    void turnPage(int direction);
    void closeBookFile();                       // 关闭文件

    static void gestureEventHandler(lv_event_t *e);
};

} // namespace esp_brookesia::apps