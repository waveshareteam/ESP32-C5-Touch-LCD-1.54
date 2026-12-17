#include "app_music.hpp"
#include "bsp/esp-bsp.h"
#include "esp_brookesia.hpp"

// esp_brookesia.hpp already includes the built-in default stylesheet macro.
// This example intentionally uses its local 240x240 stylesheet definition.
#ifdef ESP_BROOKESIA_PHONE_DEFAULT_DARK_STYLESHEET
#undef ESP_BROOKESIA_PHONE_DEFAULT_DARK_STYLESHEET
#endif
#include "./dark/stylesheet.hpp"

using namespace esp_brookesia;
using namespace esp_brookesia::systems::phone;

extern "C" void app_main(void)
{
    ESP_ERROR_CHECK(bsp_spiffs_mount());
    ESP_ERROR_CHECK(bsp_io_expander_init());

    lv_display_t *display = bsp_display_start();
    lv_indev_t *touch = bsp_display_get_input_dev();
    ESP_ERROR_CHECK(display && touch ? ESP_OK : ESP_FAIL);
    ESP_ERROR_CHECK(bsp_display_backlight_on());

    gui::LvLock::registerCallbacks(
        [](int timeout_ms) { return bsp_display_lock(timeout_ms) == ESP_OK; },
        []() { bsp_display_unlock(); return true; });

    Phone *phone = new Phone(display);
    phone->setTouchDevice(touch);
    auto *stylesheet = new Stylesheet(STYLESHEET_240_240_DARK);
    ESP_ERROR_CHECK(phone->addStylesheet(stylesheet) ? ESP_OK : ESP_FAIL);
    ESP_ERROR_CHECK(phone->activateStylesheet(stylesheet) ? ESP_OK : ESP_FAIL);
    delete stylesheet;

    {
        gui::LvLockGuard lock;
        ESP_ERROR_CHECK(phone->begin() ? ESP_OK : ESP_FAIL);
        auto *music = apps::App_music::requestInstance(false, false);
        ESP_ERROR_CHECK(phone->installApp(music) ? ESP_OK : ESP_FAIL);
    }
}
