#include "bsp/esp-bsp.h"
#include "esp_err.h"
#include "lv_demos.h"

extern "C" void app_main(void)
{
    lv_display_t *display = bsp_display_start();
    ESP_ERROR_CHECK(display == nullptr ? ESP_FAIL : ESP_OK);
    ESP_ERROR_CHECK(bsp_display_backlight_on());

    if (bsp_display_lock(portMAX_DELAY) == ESP_OK) {
        lv_demo_widgets();
        bsp_display_unlock();
    }
}
