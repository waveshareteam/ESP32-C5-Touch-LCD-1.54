#include "motion_sensor.h"

#include <stdbool.h>
#include <string.h>
#include "bmi270.h"
#include "bmm350.h"
#include "bsp/esp-bsp.h"
#include "driver/i2c_master.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

static const char *TAG = "motion_sensor";
static bmi270_handle_t *s_bmi270;
static SemaphoreHandle_t s_lock;
static bool s_initialized;
static struct bmm350_dev s_bmm350;
static i2c_master_dev_handle_t s_bmm350_i2c;
static bool s_magnetometer_initialized;

static BMM350_INTF_RET_TYPE bmm350_bus_read(uint8_t reg_addr, uint8_t *data,
                                            uint32_t len, void *context)
{
    esp_err_t ret = i2c_master_transmit_receive((i2c_master_dev_handle_t)context,
                                                &reg_addr, 1, data, len,
                                                pdMS_TO_TICKS(100));
    return ret == ESP_OK ? BMM350_OK : BMM350_E_COM_FAIL;
}

static BMM350_INTF_RET_TYPE bmm350_bus_write(uint8_t reg_addr, const uint8_t *data,
                                             uint32_t len, void *context)
{
    if (len > 32) {
        return BMM350_E_INVALID_CONFIG;
    }
    uint8_t buffer[33];
    buffer[0] = reg_addr;
    memcpy(buffer + 1, data, len);
    esp_err_t ret = i2c_master_transmit((i2c_master_dev_handle_t)context,
                                        buffer, len + 1, pdMS_TO_TICKS(100));
    return ret == ESP_OK ? BMM350_OK : BMM350_E_COM_FAIL;
}

static void bmm350_bus_delay(uint32_t period_us, void *context)
{
    (void)context;
    if (period_us >= 1000) {
        vTaskDelay(pdMS_TO_TICKS((period_us + 999) / 1000));
    } else {
        esp_rom_delay_us(period_us);
    }
}

esp_err_t motion_sensor_init(void)
{
    if (s_initialized) {
        return ESP_OK;
    }

    ESP_RETURN_ON_ERROR(bsp_i2c_init(), TAG, "Initialize I2C bus");
    i2c_master_bus_handle_t bus = bsp_i2c_get_handle();
    ESP_RETURN_ON_FALSE(bus != NULL, ESP_ERR_INVALID_STATE, TAG, "I2C bus unavailable");

    const uint8_t addresses[] = {BMI270_I2C_ADDRESS_L, BMI270_I2C_ADDRESS_H};
    esp_err_t ret = ESP_ERR_NOT_FOUND;
    for (size_t i = 0; i < sizeof(addresses); ++i) {
        const bmi270_driver_config_t driver_config = {
            .addr = addresses[i],
            .interface = BMI270_USE_I2C,
            .i2c_bus = bus,
        };
        ret = bmi270_create(&driver_config, &s_bmi270);
        if (ret == ESP_OK) {
            ESP_LOGI(TAG, "BMI270 detected at I2C address 0x%02x", addresses[i]);
            break;
        }
    }
    ESP_RETURN_ON_ERROR(ret, TAG, "BMI270 not detected");

    const bmi270_config_t config = {
        .acce_odr = BMI270_ACC_ODR_100_HZ,
        .acce_range = BMI270_ACC_RANGE_4_G,
        .gyro_odr = BMI270_GYR_ODR_100_HZ,
        .gyro_range = BMI270_GYR_RANGE_1000_DPS,
    };
    ret = bmi270_start(s_bmi270, &config);
    if (ret != ESP_OK) {
        bmi270_delete(s_bmi270);
        s_bmi270 = NULL;
        return ret;
    }

    s_lock = xSemaphoreCreateMutex();
    if (s_lock == NULL) {
        bmi270_stop(s_bmi270);
        bmi270_delete(s_bmi270);
        s_bmi270 = NULL;
        return ESP_ERR_NO_MEM;
    }
    s_initialized = true;
    return ESP_OK;
}

uint32_t motion_sensor_get_capabilities(void)
{
    uint32_t capabilities = s_initialized
                            ? MOTION_SENSOR_CAP_ACCELEROMETER | MOTION_SENSOR_CAP_GYROSCOPE
                            : 0;
    if (s_magnetometer_initialized) {
        capabilities |= MOTION_SENSOR_CAP_MAGNETOMETER;
    }
    return capabilities;
}

esp_err_t motion_sensor_init_magnetometer(void)
{
    if (s_magnetometer_initialized) {
        return ESP_OK;
    }
    ESP_RETURN_ON_ERROR(bsp_i2c_init(), TAG, "Initialize I2C for BMM350");
    i2c_master_bus_handle_t bus = bsp_i2c_get_handle();
    ESP_RETURN_ON_FALSE(bus != NULL, ESP_ERR_INVALID_STATE, TAG, "I2C bus unavailable");

    const uint8_t addresses[] = {BMM350_I2C_ADSEL_SET_LOW, BMM350_I2C_ADSEL_SET_HIGH};
    for (size_t i = 0; i < sizeof(addresses); ++i) {
        i2c_device_config_t config = {
            .dev_addr_length = I2C_ADDR_BIT_LEN_7,
            .device_address = addresses[i],
            .scl_speed_hz = 400000,
        };
        if (i2c_master_bus_add_device(bus, &config, &s_bmm350_i2c) != ESP_OK) {
            continue;
        }

        memset(&s_bmm350, 0, sizeof(s_bmm350));
        s_bmm350.read = bmm350_bus_read;
        s_bmm350.write = bmm350_bus_write;
        s_bmm350.delay_us = bmm350_bus_delay;
        s_bmm350.intf_ptr = s_bmm350_i2c;
        int8_t result = bmm350_init(&s_bmm350);
        if (s_bmm350.chip_id == BMM350_CHIP_ID) {
            if (result != BMM350_OK) {
                (void)bmm350_soft_reset(&s_bmm350);
                bmm350_bus_delay(BMM350_SOFT_RESET_DELAY + 10000, s_bmm350_i2c);
            }
            result = bmm350_set_odr_performance(BMM350_DATA_RATE_100HZ,
                                                BMM350_AVERAGING_4, &s_bmm350);
            if (result == BMM350_OK) {
                result = bmm350_enable_axes(BMM350_X_EN, BMM350_Y_EN,
                                            BMM350_Z_EN, &s_bmm350);
            }
            if (result == BMM350_OK) {
                result = bmm350_set_powermode(BMM350_NORMAL_MODE, &s_bmm350);
            }
            if (result == BMM350_OK) {
                s_magnetometer_initialized = true;
                ESP_LOGI(TAG, "BMM350 detected at I2C address 0x%02x", addresses[i]);
                return ESP_OK;
            }
        }
        i2c_master_bus_rm_device(s_bmm350_i2c);
        s_bmm350_i2c = NULL;
    }
    return ESP_ERR_NOT_FOUND;
}

esp_err_t motion_sensor_read_imu(motion_sensor_imu_sample_t *sample)
{
    ESP_RETURN_ON_FALSE(sample != NULL, ESP_ERR_INVALID_ARG, TAG, "sample is NULL");
    ESP_RETURN_ON_FALSE(s_initialized, ESP_ERR_INVALID_STATE, TAG, "sensor not initialized");
    ESP_RETURN_ON_FALSE(xSemaphoreTake(s_lock, pdMS_TO_TICKS(50)) == pdTRUE,
                        ESP_ERR_TIMEOUT, TAG, "sensor lock timeout");

    esp_err_t ret = bmi270_get_acce_data(s_bmi270,
                                         &sample->acceleration_g.x,
                                         &sample->acceleration_g.y,
                                         &sample->acceleration_g.z);
    if (ret == ESP_OK) {
        ret = bmi270_get_gyro_data(s_bmi270,
                                   &sample->angular_rate_dps.x,
                                   &sample->angular_rate_dps.y,
                                   &sample->angular_rate_dps.z);
    }
    xSemaphoreGive(s_lock);
    return ret;
}

esp_err_t motion_sensor_read_magnetic(motion_sensor_magnetic_sample_t *sample)
{
    ESP_RETURN_ON_FALSE(sample != NULL, ESP_ERR_INVALID_ARG, TAG, "sample is NULL");
    ESP_RETURN_ON_FALSE(s_magnetometer_initialized, ESP_ERR_INVALID_STATE,
                        TAG, "BMM350 not initialized");
    struct bmm350_mag_temp_data data = {0};
    int8_t result = bmm350_get_compensated_mag_xyz_temp_data(&data, &s_bmm350);
    if (result != BMM350_OK) {
        return ESP_FAIL;
    }
    sample->magnetic_field_ut.x = data.x;
    sample->magnetic_field_ut.y = data.y;
    sample->magnetic_field_ut.z = data.z;
    return ESP_OK;
}
