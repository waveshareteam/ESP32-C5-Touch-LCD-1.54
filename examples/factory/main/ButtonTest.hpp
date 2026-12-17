#pragma once

#include <array>
#include "bsp/esp-bsp.h"
#include "driver/gpio.h"
#include "esp_io_expander.h"
#include "systems/phone/esp_brookesia_phone_app.hpp"
#include "ui/settings_page_common.hpp"

class ButtonTest final : public esp_brookesia::systems::phone::App {
    struct Key {
        lv_obj_t *row = nullptr;
        lv_obj_t *state = nullptr;
        lv_obj_t *count_label = nullptr;
        unsigned count = 0;
        int stable = -1;
        int candidate = -1;
        bool error = false;

        void sample(int pressed)
        {
            if (pressed < 0) {
                candidate = -1;
                if (error) return;
                error = true;
            } else {
                // Require two consecutive samples. Preserve the last stable
                // state across a bus error so a held key isn't counted twice.
                if (candidate != pressed) {
                    candidate = pressed;
                    return;
                }
                if (!error && stable == pressed) return;
                if (pressed && stable != 1) {
                    lv_label_set_text_fmt(count_label, "%u", ++count);
                }
                stable = pressed;
                error = false;
            }
            lv_obj_set_style_bg_color(row, lv_color_hex(error ? 0xFFE9E4 : pressed ? 0xC9F6DF : 0xFFFFFF), 0);
            lv_obj_set_style_text_color(state, lv_color_hex(error ? 0xB03826 : pressed ? 0x007746 : 0x64748B), 0);
            lv_label_set_text(state, error ? "Error" : pressed ? "Pressed" : "Released");
        }
    };

    Key keys[3];
    lv_obj_t *page = nullptr;
    lv_timer_t *timer = nullptr;
    bool boot_ready = false;

    static const lv_image_dsc_t *icon()
    {
        static constexpr auto pixels = [] {
            std::array<uint32_t, 64 * 64> data{};
            for (int y = 0; y < 64; ++y) {
                for (int x = 0; x < 64; ++x) {
                    int dx = x < 15 ? 15 - x : x > 48 ? x - 48 : 0;
                    int dy = y < 15 ? 15 - y : y > 48 ? y - 48 : 0;
                    if (dx * dx + dy * dy > 225) continue;
                    auto &pixel = data[y * 64 + x];
                    pixel = 0xFF183369 + y * 0x00010202;
                    for (int i = 0; i < 3; ++i) {
                        int a = x - 14 - 18 * i;
                        int b = y - (i == 1 ? 23 : 37);
                        if (a*a + b*b <= 49) pixel = i == 1 ? 0xFF52EDAC : 0xFFFFFFFF;
                        else if (a >= -2 && a <= 2 && y >= 17 && y <= 46) pixel = 0xFF94BBF7;
                    }
                }
            }
            return data;
        }();
        static const lv_image_dsc_t image = [] {
            lv_image_dsc_t d{};
            d.header.magic = LV_IMAGE_HEADER_MAGIC;
            d.header.cf = LV_COLOR_FORMAT_ARGB8888;
            d.header.w = d.header.h = 64;
            d.header.stride = 64 * 4;
            d.data_size = sizeof(pixels);
            d.data = reinterpret_cast<const uint8_t *>(pixels.data());
            return d;
        }();
        return &image;
    }

    void poll()
    {
        keys[0].sample(boot_ready ? !gpio_get_level(BSP_BUTTON_BOOT) : -1);
        auto expander = bsp_get_io_expander();
        uint32_t levels = 0;
        bool ok = expander && esp_io_expander_get_level(expander, BSP_EXIO_KEY | BSP_EXIO_PWR, &levels) == ESP_OK;
        keys[1].sample(ok ? !(levels & BSP_EXIO_KEY) : -1);
        keys[2].sample(ok ? !!(levels & BSP_EXIO_PWR) : -1);
    }

    static lv_obj_t *label(lv_obj_t *parent, const char *text, int x, int y, uint32_t color)
    {
        auto *obj = lv_label_create(parent);
        settings_ui::style_text(obj, color);
        lv_label_set_text(obj, text);
        lv_obj_set_pos(obj, x, y);
        return obj;
    }

public:
    ButtonTest() : App("Buttons", icon(), true, false, false) {}
    bool init() override { return true; }
    bool run() override
    {
        close();
        gpio_config_t cfg{};
        cfg.pin_bit_mask = BIT64(BSP_BUTTON_BOOT);
        cfg.mode = GPIO_MODE_INPUT;
        cfg.pull_up_en = GPIO_PULLUP_ENABLE;
        boot_ready = gpio_config(&cfg) == ESP_OK;
        page = lv_obj_create(lv_screen_active());
        settings_ui::style_sheet(page);
        label(page, "Button test", 6, 8, 0x172639);
        auto *reset = lv_button_create(page);
        lv_obj_set_size(reset, 68, 30);
        lv_obj_align(reset, LV_ALIGN_TOP_RIGHT, 0, 0);
        lv_obj_center(label(reset, "Reset", 0, 0, 0xFFFFFF));
        lv_obj_add_event_cb(reset, [](lv_event_t *e) {
            auto *app = static_cast<ButtonTest *>(lv_event_get_user_data(e));
            for (auto &key : app->keys) {
                key.count = 0;
                lv_label_set_text(key.count_label, "0");
            }
        }, LV_EVENT_CLICKED, this);
        const char *names[] = {"BOOT", "KEY", "PWR"};
        const char *pins[] = {"GPIO28", "EXIO5", "EXIO4"};
        label(page, "Input", 8, 38, 0x64748B);
        label(page, "State", 85, 38, 0x64748B);
        label(page, "Count", 170, 38, 0x64748B);
        for (int i = 0; i < 3; ++i) {
            auto &k = keys[i];
            k = Key{};
            k.row = lv_obj_create(page);
            lv_obj_remove_style_all(k.row);
            lv_obj_remove_flag(k.row, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_size(k.row, 224, 50);
            lv_obj_set_pos(k.row, 0, 60 + 56 * i);
            lv_obj_set_style_radius(k.row, 9, 0);
            lv_obj_set_style_bg_opa(k.row, LV_OPA_COVER, 0);
            lv_obj_set_style_bg_color(k.row, lv_color_white(), 0);
            label(k.row, names[i], 8, 6, 0x172639);
            label(k.row, pins[i], 8, 26, 0x64748B);
            k.state = label(k.row, "--", 78, 16, 0x64748B);
            k.count_label = label(k.row, "0", 0, 0, 0x2266DD);
            lv_obj_align(k.count_label, LV_ALIGN_RIGHT_MID, -12, 0);
        }
        timer = lv_timer_create([](lv_timer_t *t) {
            static_cast<ButtonTest *>(lv_timer_get_user_data(t))->poll();
        }, 20, this);
        if (!timer) { close(); return false; }
        poll();
        return true;
    }
    bool pause() override { if (timer) lv_timer_pause(timer); return true; }
    bool resume() override {
        for (auto &key : keys) key.candidate = -1;
        if (timer) lv_timer_resume(timer);
        return true;
    }
    bool close() override {
        if (timer) { lv_timer_delete(timer); timer = nullptr; }
        if (page) { lv_obj_delete(page); page = nullptr; }
        return true;
    }
    bool deinit() override { return close(); }
    bool back() override { close(); return notifyCoreClosed(); }
};
