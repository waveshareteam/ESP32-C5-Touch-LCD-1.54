#include "bmi270.h"
#include "bsp/esp-bsp.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "bmi270_example";

static bmi270_handle_t *init_bmi270()
{
    i2c_master_bus_handle_t bus = bsp_i2c_get_handle();
    const uint8_t addresses[] = {BMI270_I2C_ADDRESS_L, BMI270_I2C_ADDRESS_H};
    bmi270_handle_t *sensor = nullptr;

    for (uint8_t address : addresses) {
        const bmi270_driver_config_t driver = {
            .addr = address,
            .interface = BMI270_USE_I2C,
            .i2c_bus = bus,
        };
        if (bmi270_create(&driver, &sensor) == ESP_OK) {
            ESP_LOGI(TAG, "BMI270 found at 0x%02X", address);
            break;
        }
    }
    if (!sensor) return nullptr;

    const bmi270_config_t config = {
        .acce_odr = BMI270_ACC_ODR_100_HZ,
        .acce_range = BMI270_ACC_RANGE_4_G,
        .gyro_odr = BMI270_GYR_ODR_100_HZ,
        .gyro_range = BMI270_GYR_RANGE_1000_DPS,
    };
    if (bmi270_start(sensor, &config) != ESP_OK) {
        bmi270_delete(sensor);
        return nullptr;
    }
    return sensor;
}

extern "C" void app_main(void)
{
    bmi270_handle_t *sensor = init_bmi270();
    ESP_ERROR_CHECK(sensor ? ESP_OK : ESP_ERR_NOT_FOUND);

    while (true) {
        float ax, ay, az, gx, gy, gz;
        ESP_ERROR_CHECK(bmi270_get_acce_data(sensor, &ax, &ay, &az));
        ESP_ERROR_CHECK(bmi270_get_gyro_data(sensor, &gx, &gy, &gz));
        ESP_LOGI(TAG, "ACC[g] X=%+.3f Y=%+.3f Z=%+.3f | GYR[dps] X=%+.2f Y=%+.2f Z=%+.2f",
                 ax, ay, az, gx, gy, gz);
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}
