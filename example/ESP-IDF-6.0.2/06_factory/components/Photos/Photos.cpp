/*
 * SPDX-FileCopyrightText: 2023-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "Photos.hpp"
#include "lvgl.h"
#include "esp_brookesia.hpp"
#ifdef ESP_UTILS_LOG_TAG
#undef ESP_UTILS_LOG_TAG
#endif
#define ESP_UTILS_LOG_TAG "BS:Photos"
#include "esp_lib_utils.h"
#include "sdkconfig.h"
#include "bsp/esp-bsp.h"
#include "photo_init/photo_init.h"
 
LV_IMG_DECLARE(img_app_gallery);

generic_file_list_t jpg_files;

#define APP_NAME "Photos"

namespace esp_brookesia::apps
{

    Photos *Photos::_instance = nullptr;

    Photos *Photos::requestInstance(bool use_status_bar, bool use_navigation_bar)
    {
        if (_instance == nullptr)
        {
            _instance = new Photos(use_status_bar, use_navigation_bar);
        }
        return _instance;
    }

    Photos::Photos(bool use_status_bar, bool use_navigation_bar) : App(APP_NAME, &img_app_gallery, true, use_status_bar, use_navigation_bar)                                   
    {
    }

    Photos::~Photos()
    {

    }

    bool Photos::run(void)
    {
        ESP_UTILS_LOGD("Run");
        if (!bsp_sdcard_get_handle()) {
            esp_err_t err = bsp_sdcard_mount();
            if (err != ESP_OK) ESP_LOGW("Photos", "SD mount failed: %s", esp_err_to_name(err));
        }
        jpg_files = {};
        get_file_list_by_ext(BSP_SD_MOUNT_POINT "/photo", ".jpg", &jpg_files);
        generic_file_list_t more = {};
        get_file_list_by_ext(BSP_SD_MOUNT_POINT "/photo", ".jpeg", &more);
        if (more.count) {
            auto **joined = static_cast<char **>(realloc(jpg_files.list, (jpg_files.count + more.count) * sizeof(char *)));
            if (joined) {
                jpg_files.list = joined;
                for (int i = 0; i < more.count; ++i) jpg_files.list[jpg_files.count++] = more.list[i];
            } else {
                for (int i = 0; i < more.count; ++i) free(more.list[i]);
            }
            free(more.list);
        }
        init_photo_ui_screen(lv_screen_active(), &jpg_files);
        return true;
    }

    bool Photos::back(void)
    {
        ESP_UTILS_LOGD("Back");
        if (photo_back_to_list()) return true;
        ESP_UTILS_CHECK_FALSE_RETURN(notifyCoreClosed(), false, "Notify core closed failed");
        return true;
    }

    bool Photos::close(void)
    {
        ESP_UTILS_LOGD("Close");
        deinit_photo_player();
        for (int i = 0; i < jpg_files.count; ++i) free(jpg_files.list[i]);
        free(jpg_files.list);
        jpg_files = {};
        return true;
    }

    bool Photos::init()
    {
        ESP_UTILS_LOGD("Init");
        
        return true;
    }

    bool Photos::deinit()
    {
        ESP_UTILS_LOGD("Deinit");
        return true;
    }

    bool Photos::pause()
    {
        ESP_UTILS_LOGD("Pause");

        return true;
    }

    bool Photos::resume()
    {
        ESP_UTILS_LOGD("Resume");

        return true;
    }

} // namespace esp_brookesia::apps