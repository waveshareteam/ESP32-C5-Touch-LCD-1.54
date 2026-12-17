#include "bsp/esp-bsp.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "rtc_example";

extern "C" void app_main(void)
{
    pcf85063a_dev_t *rtc = bsp_pcf85063a_drv_init();
    ESP_ERROR_CHECK(rtc ? ESP_OK : ESP_ERR_NOT_FOUND);

    while (true) {
        pcf85063a_datetime_t now = {};
        esp_err_t ret = pcf85063a_get_time_date(rtc, &now);
        if (ret == ESP_OK) {
            ESP_LOGI(TAG, "%02u-%02u-%02u %02u:%02u:%02u",
                     (unsigned)now.year, (unsigned)now.month, (unsigned)now.day,
                     (unsigned)now.hour, (unsigned)now.min, (unsigned)now.sec);
        } else {
            ESP_LOGE(TAG, "RTC read failed: %s", esp_err_to_name(ret));
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
