/*
 * SPDX-FileCopyrightText: 2023-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "AIChats.hpp"
#include <cstring>
#include "lvgl.h"
#include "esp_brookesia.hpp"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "bsp_board_extra.h"
#ifdef ESP_UTILS_LOG_TAG
#undef ESP_UTILS_LOG_TAG
#endif
#define ESP_UTILS_LOG_TAG "BS:AIChats"
#include "esp_lib_utils.h"

LV_IMG_DECLARE(img_app_aichats);

#define APP_NAME "AIChats"

namespace esp_brookesia::apps
{

    AIChats *AIChats::_instance = nullptr;

    AIChats *AIChats::requestInstance(bool use_status_bar, bool use_navigation_bar)
    {
        if (_instance == nullptr)
        {
            _instance = new AIChats(use_status_bar, use_navigation_bar);
        }
        return _instance;
    }

    AIChats::AIChats(bool use_status_bar, bool use_navigation_bar) : App(APP_NAME, &img_app_aichats, true, use_status_bar, use_navigation_bar)
    {
    }

    AIChats::~AIChats()
    {
    }

    bool AIChats::run(void)
    {
        ESP_UTILS_LOGD("Run");

        const auto *app = esp_partition_find_first(ESP_PARTITION_TYPE_APP,
                                                    ESP_PARTITION_SUBTYPE_APP_OTA_0, nullptr);
        const auto *assets = esp_partition_find_first(ESP_PARTITION_TYPE_DATA,
                                                       ESP_PARTITION_SUBTYPE_ANY, "assets");
        uint32_t header[3] = {};
        esp_app_desc_t desc = {};
        esp_err_t err = app && assets ? esp_ota_get_partition_description(app, &desc) : ESP_ERR_NOT_FOUND;
        if (err == ESP_OK && std::strncmp(desc.project_name, "xiaozhi", sizeof(desc.project_name)) != 0) {
            err = ESP_ERR_INVALID_VERSION;
        }
        if (err == ESP_OK) {
            err = esp_partition_read(assets, 0, header, sizeof(header));
            if (err == ESP_OK && (!header[0] || !header[2] || header[2] > assets->size - sizeof(header))) {
                err = ESP_ERR_INVALID_SIZE;
            }
        }
        if (err == ESP_OK) {
            err = esp_ota_set_boot_partition(app);
        }
        if (err == ESP_OK) {
            Audio_Prepare_For_Reboot();
            esp_restart();
        }
        ESP_LOGE("AIChats", "Cannot start XiaoZhi: %s", esp_err_to_name(err));
        auto *message = lv_label_create(lv_screen_active());
        lv_label_set_text(message, "XiaoZhi unavailable\nFlash the full firmware");
        lv_obj_set_style_text_align(message, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_center(message);

        return true;
    }

    bool AIChats::back(void)
    {
        ESP_UTILS_LOGD("Back");
        // If the app needs to exit, call notifyCoreClosed() to notify the core to close the app
        ESP_UTILS_CHECK_FALSE_RETURN(notifyCoreClosed(), false, "Notify core closed failed");
        return true;
    }

    bool AIChats::close(void)
    {
        ESP_UTILS_LOGD("Close");
        return true;
    }

    bool AIChats::init()
    {
        ESP_UTILS_LOGD("Init");
        return true;
    }

    bool AIChats::deinit()
    {
        ESP_UTILS_LOGD("Deinit");
        return true;
    }

    bool AIChats::pause()
    {
        ESP_UTILS_LOGD("Pause");
        return true;
    }

    bool AIChats::resume()
    {
        ESP_UTILS_LOGD("Resume");
        return true;
    }
} // namespace esp_brookesia::apps
