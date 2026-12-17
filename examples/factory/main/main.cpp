/*
 * SPDX-FileCopyrightText: 2023-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */
#include "esp_netif_sntp.h"
#include "esp_sntp.h"
#include "nvs_flash.h"
#include "bsp/esp-bsp.h"
#include "esp_brookesia.hpp"
#include "boost/thread.hpp"
#ifdef ESP_UTILS_LOG_TAG
#   undef ESP_UTILS_LOG_TAG
#endif
#define ESP_UTILS_LOG_TAG "Main"
#include "esp_lib_utils.h"

#include "./dark/stylesheet.hpp"
#include "lv_demos.h"


#include "esp_brookesia_app_squareline_demo.hpp"
#include "app_music.hpp"
#include "app_settings.hpp"
#include "SpecAnalyzer.hpp"
#include "CompassApp.hpp"
#include "ImuBall.hpp"
#include "EBook.hpp"
#include "VideoPlayer.hpp"
#include "Photos.hpp"
#include "AIChats.hpp"
#include "ButtonTest.hpp"

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "system_manage_service.h"

using namespace esp_brookesia;
using namespace esp_brookesia::gui;
using namespace esp_brookesia::systems::phone;
using namespace esp_brookesia::apps;

#define TAG   "main"

constexpr bool EXAMPLE_SHOW_MEM_INFO = true;
static SemaphoreHandle_t xSemaphore = NULL;
sys_manage_service_t *sms;

static pcf85063a_dev_t *_pcf85063a_dev = NULL;
char datetime_str[256];
extern "C" void app_main(void)
{
    
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    ESP_ERROR_CHECK(bsp_spiffs_mount());


    sms = system_manage_service_init();


    gpio_config_t sd_cs_config = {
        .pin_bit_mask = BIT64(BSP_SD_SPI_CS),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&sd_cs_config));
    ESP_ERROR_CHECK(gpio_set_level(BSP_SD_SPI_CS, 1));
    ESP_ERROR_CHECK(gpio_set_direction(BSP_LCD_CS, GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_level(BSP_LCD_CS, 1));

    xSemaphore = xSemaphoreCreateBinary();
    ESP_ERROR_CHECK(bsp_io_expander_init());
    ESP_ERROR_CHECK(esp_io_expander_set_dir(
        bsp_get_io_expander(), BSP_EXIO_KEY | BSP_EXIO_PWR, IO_EXPANDER_INPUT));
    ESP_UTILS_LOGI("Display ESP-Brookesia phone demo");

    lv_display_t *disp = bsp_display_start();
    lv_indev_t *tp = bsp_display_get_input_dev();
    ESP_UTILS_CHECK_NULL_EXIT(disp, "Display init failed");
    ESP_UTILS_CHECK_NULL_EXIT(tp, "Touch init failed");
    ESP_UTILS_CHECK_ERROR_EXIT(bsp_display_backlight_on(), "Turn on display backlight failed");

    LvLock::registerCallbacks([](int timeout_ms) {
        esp_err_t ret = bsp_display_lock(timeout_ms);
        ESP_UTILS_CHECK_FALSE_RETURN(ret == ESP_OK, false, "Lock failed (timeout_ms: %d)", timeout_ms);

        return true;
    }, []() {
        bsp_display_unlock();
        return true;
    });

    ESP_LOGI(TAG, "Create phone object");
    systems::phone::Phone *phone = new systems::phone::Phone(disp);
    phone->setTouchDevice(tp);

    Stylesheet *stylesheet = new systems::phone::Stylesheet(STYLESHEET_240_240_DARK);
    ESP_UTILS_CHECK_NULL_EXIT(stylesheet, "Create stylesheet failed");

    ESP_UTILS_LOGI("Using stylesheet (%s)", stylesheet->core.name);
    ESP_UTILS_CHECK_FALSE_EXIT(phone->addStylesheet(stylesheet), "Add stylesheet failed");
    ESP_UTILS_CHECK_FALSE_EXIT(phone->activateStylesheet(stylesheet), "Activate stylesheet failed");
    delete stylesheet;

    {
        LvLockGuard gui_guard;

        ESP_UTILS_CHECK_FALSE_EXIT(phone->begin(), "Begin failed");

        std::vector<systems::base::Manager::RegistryAppInfo> inited_apps;
        ESP_UTILS_CHECK_FALSE_EXIT(phone->initAppFromRegistry(inited_apps), "Init app registry failed");
        ESP_UTILS_CHECK_FALSE_EXIT(phone->installAppFromRegistry(inited_apps), "Install app registry failed");

        auto app3 = esp_brookesia::apps::SquarelineDemo::requestInstance();
        ESP_UTILS_CHECK_FALSE_EXIT(phone->installApp(app3), "Start Squareline demo failed");

        ESP_UTILS_CHECK_FALSE_EXIT(phone->installApp(AIChats::requestInstance()), "Install AIChats failed");

        auto settings_app = esp_brookesia::apps::App_settings::requestInstance(false, false);
        ESP_UTILS_CHECK_FALSE_EXIT(phone->installApp(settings_app), "Install Settings failed");

        auto music_app = esp_brookesia::apps::App_music::requestInstance(false, false);
        ESP_UTILS_CHECK_FALSE_EXIT(phone->installApp(music_app), "Install Music failed");

        auto analyzer_app = esp_brookesia::apps::SpecAnalyzer::requestInstance(false, false);
        ESP_UTILS_CHECK_FALSE_EXIT(phone->installApp(analyzer_app), "Install SpecAnalyzer failed");

        // auto compass_app = esp_brookesia::apps::CompassApp::requestInstance(false, false);
        // ESP_UTILS_CHECK_FALSE_EXIT(phone->installApp(compass_app), "Install Compass failed");

        auto ball_app = esp_brookesia::apps::ImuBall::requestInstance(false, false);
        ESP_UTILS_CHECK_FALSE_EXIT(phone->installApp(ball_app), "Install Gravity Ball failed");

        ESP_UTILS_CHECK_FALSE_EXIT(phone->installApp(new ButtonTest()), "Install Buttons failed");

        ESP_UTILS_CHECK_FALSE_EXIT(phone->installApp(EBook::requestInstance(false, false)), "Install EBook failed");
        // ESP_UTILS_CHECK_FALSE_EXIT(phone->installApp(VideoPlayer::requestInstance(false, false)), "Install VideoPlayer failed");

        ESP_UTILS_CHECK_FALSE_EXIT(phone->installApp(Photos::requestInstance(false, false)), "Install Photos failed");
        

        phone->getDisplay().getStatusBar()->setWifiIconState(0);
        lv_timer_create([](lv_timer_t *t) {
            time_t now;
            struct tm timeinfo;
            Phone *phone = (Phone *)t->user_data;

            ESP_UTILS_CHECK_NULL_EXIT(phone, "Invalid phone");

            time(&now);
            localtime_r(&now, &timeinfo);

            ESP_UTILS_CHECK_FALSE_EXIT(
                phone->getDisplay().getStatusBar()->setClock(timeinfo.tm_hour, timeinfo.tm_min),
                "Refresh status bar failed"
            );

        }, 1000, phone);
    }

    if constexpr (EXAMPLE_SHOW_MEM_INFO) {
        esp_utils::thread_config_guard thread_config({
            .name = "mem_info",
            .stack_size = 4096,
        });
        boost::thread([ = ]() {
            char buffer[128];    /* Make sure buffer is enough for `sprintf` */
            size_t internal_free = 0;
            size_t internal_total = 0;
            size_t external_free = 0;
            size_t external_total = 0;

            while (1) 
            {
                internal_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
                internal_total = heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
                external_free = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
                external_total = heap_caps_get_total_size(MALLOC_CAP_SPIRAM);
                sprintf(buffer,
                        "\t           Biggest /     Free /    Total\n"
                        "\t  SRAM : [%8d / %8d / %8d]\n"
                        "\t PSRAM : [%8d / %8d / %8d]",
                        heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), internal_free, internal_total,
                        heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM), external_free, external_total);
                //ESP_UTILS_LOGI("\n%s", buffer);
                
                {
                    LvLockGuard gui_guard;
                    ESP_UTILS_CHECK_FALSE_EXIT(
                        phone->getDisplay().getRecentsScreen()->setMemoryLabel(
                            internal_free / 1024, internal_total / 1024, external_free / 1024, external_total / 1024
                        ), "Set memory label failed"
                    );
                }

                boost::this_thread::sleep_for(boost::chrono::seconds(2));
            }
        }).detach();
    }

}



// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "esp_log.h"
// #include "esp_err.h"
// #include "esp_check.h"
// #include "esp_codec_dev.h"
// #include "esp_rom_sys.h"
// #include "driver/gpio.h"
// #include "driver/i2c_master.h"
// #include "bmi270.h"
// #include "bmm350.h"

// #include "bsp/esp-bsp.h"
// #include "axp2101_drv/axp2101_drv.hpp"

// #include <stdio.h>
// #include <stdint.h>
// #include <string.h>
// #include <stdlib.h>
// #include <math.h>

// static const char *TAG = "bmi270_test";
// static const char *BMM350_TAG = "bmm350_test";

// #define BMI270_CONFIG_FILE_SIZE            (8192)
// #define BMI270_SPI_READ_MSK                (0x80)
// #define BMI270_RAW_DATA_READ_LEN           (6)
// #define BMI270_FILE_WRITE_LEN              (32)
// #define BMI270_STATUS_CHECK_CNT            (10)
// #define BMI270_POWER_ON_TIME_MS            (10)
// #define BMI270_SOFT_RESET_TIME_MS          (10)
// #define BMI270_STATUS_CHECK_PERIOD_MS      (50)
// #define BMI270_CMD_SOFT_RESET              (0xB6)
// #define RAD_TO_DEGREE                      (57.2957795f)
// #define DEGREE_TO_RAD                      (0.0174532925f)
// #define BMM350_CALIBRATION_TIME_MS         (20000)
// #define BMM350_HEADING_FILTER_ALPHA        (0.18f)
// #define BMI270_STATUS_INIT_OK              (0x01)
// #define BMI270_GYR_EN_MSK                  (0x02)
// #define BMI270_ACC_EN_MSK                  (0x04)
// #define BMI270_TEMP_EN_MSK                 (0x08)
// #define BMI270_ODR_MSK                     (0xF0)
// #define BMI270_GYR_RANGE_MSK               (0xF8)
// #define BMI270_CHIP_ID_REG                 (0x00)
// #define BMI270_INTERNAL_STATUS_REG         (0x21)
// #define BMI270_ACC_X_LSB_REG               (0x0C)
// #define BMI270_GYR_X_LSB_REG               (0x12)
// #define BMI270_ACC_CONF_REG                (0x40)
// #define BMI270_ACC_RANGE_REG               (0x41)
// #define BMI270_GYR_CONF_REG                (0x42)
// #define BMI270_GYR_RANGE_REG               (0x43)
// #define BMI270_INIT_CTRL_REG               (0x59)
// #define BMI270_INIT_ADDR_0_REG             (0x5B)
// #define BMI270_INIT_DATA_REG               (0x5E)
// #define BMI270_PWR_CONF_REG                (0x7C)
// #define BMI270_PWR_CTRL_REG                (0x7D)
// #define BMI270_CMD_REG                     (0x7E)

// extern "C" const uint8_t bmi270_config_file[BMI270_CONFIG_FILE_SIZE];

// static void write_le16(FILE *file, uint16_t value)
// {
//     uint8_t data[2] = {
//         (uint8_t)(value & 0xff),
//         (uint8_t)((value >> 8) & 0xff),
//     };
//     fwrite(data, 1, sizeof(data), file);
// }

// static void write_le32(FILE *file, uint32_t value)
// {
//     uint8_t data[4] = {
//         (uint8_t)(value & 0xff),
//         (uint8_t)((value >> 8) & 0xff),
//         (uint8_t)((value >> 16) & 0xff),
//         (uint8_t)((value >> 24) & 0xff),
//     };
//     fwrite(data, 1, sizeof(data), file);
// }

// static void write_wav_header(FILE *file, uint32_t sample_rate, uint16_t channels,
//                              uint16_t bits_per_sample, uint32_t data_size)
// {
//     const uint32_t byte_rate = sample_rate * channels * bits_per_sample / 8;
//     const uint16_t block_align = channels * bits_per_sample / 8;

//     fwrite("RIFF", 1, 4, file);
//     write_le32(file, 36 + data_size);
//     fwrite("WAVE", 1, 4, file);
//     fwrite("fmt ", 1, 4, file);
//     write_le32(file, 16);
//     write_le16(file, 1);
//     write_le16(file, channels);
//     write_le32(file, sample_rate);
//     write_le32(file, byte_rate);
//     write_le16(file, block_align);
//     write_le16(file, bits_per_sample);
//     fwrite("data", 1, 4, file);
//     write_le32(file, data_size);
// }

// static esp_err_t record_wav_5s(const char *path)
// {
//     constexpr uint32_t sample_rate = 16000;
//     constexpr uint16_t channels = 1;
//     constexpr uint16_t bits_per_sample = 16;
//     constexpr uint32_t record_seconds = 5;
//     constexpr size_t chunk_size = 2048;
//     const uint32_t data_size = sample_rate * channels * (bits_per_sample / 8) * record_seconds;

//     FILE *file = fopen(path, "wb");
//     if (file == NULL) {
//         ESP_LOGE(TAG, "Open %s failed", path);
//         return ESP_FAIL;
//     }

//     write_wav_header(file, sample_rate, channels, bits_per_sample, data_size);

//     esp_codec_dev_handle_t mic = bsp_audio_codec_microphone_init();
//     if (mic == NULL) {
//         ESP_LOGE(TAG, "Microphone codec init failed");
//         fclose(file);
//         return ESP_FAIL;
//     }

//     esp_codec_dev_sample_info_t fs = {
//         .bits_per_sample = bits_per_sample,
//         .channel = channels,
//         .channel_mask = 0,
//         .sample_rate = sample_rate,
//     };

//     int ret = esp_codec_dev_open(mic, &fs);
//     if (ret != ESP_CODEC_DEV_OK) {
//         ESP_LOGE(TAG, "Open microphone codec failed: %d", ret);
//         fclose(file);
//         return ESP_FAIL;
//     }

//     esp_codec_dev_set_in_gain(mic, 30.0f);

//     uint8_t *buffer = (uint8_t *)malloc(chunk_size);
//     if (buffer == NULL) {
//         ESP_LOGE(TAG, "No memory for record buffer");
//         esp_codec_dev_close(mic);
//         fclose(file);
//         return ESP_ERR_NO_MEM;
//     }

//     uint32_t written = 0;

//     ESP_LOGI(TAG, "Recording %u seconds to %s", (unsigned int)record_seconds, path);
//     while (written < data_size) {
//         const uint32_t remain = data_size - written;
//         const int read_size = (remain > chunk_size) ? chunk_size : remain;

//         ret = esp_codec_dev_read(mic, buffer, read_size);
//         if (ret != ESP_CODEC_DEV_OK) {
//             ESP_LOGE(TAG, "Read microphone failed: %d", ret);
//             esp_codec_dev_close(mic);
//             free(buffer);
//             fclose(file);
//             return ESP_FAIL;
//         }

//         if (fwrite(buffer, 1, read_size, file) != (size_t)read_size) {
//             ESP_LOGE(TAG, "Write WAV data failed");
//             esp_codec_dev_close(mic);
//             free(buffer);
//             fclose(file);
//             return ESP_FAIL;
//         }

//         written += read_size;
//     }

//     esp_codec_dev_close(mic);
//     free(buffer);
//     fclose(file);
//     ESP_LOGI(TAG, "Record done, wrote %u bytes PCM data", (unsigned int)written);

//     return ESP_OK;
// }

// static void scan_i2c_bus(i2c_master_bus_handle_t i2c_bus)
// {
//     ESP_LOGI(TAG, "I2C scan start");
//     for (uint8_t addr = 0x08; addr < 0x78; addr++) {
//         esp_err_t ret = i2c_master_probe(i2c_bus, addr, 50);
//         if (ret == ESP_OK) {
//             ESP_LOGI(TAG, "I2C device found at 0x%02X", addr);
//         }
//     }
//     ESP_LOGI(TAG, "I2C scan done");
// }

// static BMM350_INTF_RET_TYPE bmm350_i2c_read(uint8_t reg_addr, uint8_t *reg_data, uint32_t len, void *intf_ptr)
// {
//     i2c_master_dev_handle_t i2c_dev = (i2c_master_dev_handle_t)intf_ptr;
//     esp_err_t ret = i2c_master_transmit_receive(i2c_dev, &reg_addr, 1, reg_data, len, pdMS_TO_TICKS(1000));
//     return (ret == ESP_OK) ? BMM350_OK : BMM350_E_COM_FAIL;
// }

// static BMM350_INTF_RET_TYPE bmm350_i2c_write(uint8_t reg_addr, const uint8_t *reg_data, uint32_t len, void *intf_ptr)
// {
//     i2c_master_dev_handle_t i2c_dev = (i2c_master_dev_handle_t)intf_ptr;
//     uint8_t write_buffer[32 + 1] = {0};

//     if (len > 32) {
//         return BMM350_E_INVALID_CONFIG;
//     }

//     write_buffer[0] = reg_addr;
//     memcpy(&write_buffer[1], reg_data, len);

//     esp_err_t ret = i2c_master_transmit(i2c_dev, write_buffer, len + 1, pdMS_TO_TICKS(1000));
//     return (ret == ESP_OK) ? BMM350_OK : BMM350_E_COM_FAIL;
// }

// static void bmm350_delay_us(uint32_t period, void *intf_ptr)
// {
//     (void)intf_ptr;
//     if (period >= 1000) {
//         vTaskDelay(pdMS_TO_TICKS((period + 999) / 1000));
//     } else {
//         esp_rom_delay_us(period);
//     }
// }

// static esp_err_t bmm350_check_result(const char *api_name, int8_t result)
// {
//     if (result == BMM350_OK) {
//         return ESP_OK;
//     }

//     ESP_LOGE(BMM350_TAG, "%s failed: %d", api_name, result);
//     return ESP_FAIL;
// }

// static esp_err_t bmm350_read_chip_id_raw(i2c_master_dev_handle_t i2c_dev,
//                                          uint8_t *dummy0,
//                                          uint8_t *dummy1,
//                                          uint8_t *chip_id)
// {
//     uint8_t reg_addr = BMM350_REG_CHIP_ID;
//     uint8_t read_buffer[BMM350_DUMMY_BYTES + 1] = {0};
//     esp_err_t ret = i2c_master_transmit_receive(i2c_dev,
//                                                 &reg_addr,
//                                                 1,
//                                                 read_buffer,
//                                                 sizeof(read_buffer),
//                                                 pdMS_TO_TICKS(1000));
//     *dummy0 = read_buffer[0];
//     *dummy1 = read_buffer[1];
//     *chip_id = read_buffer[BMM350_DUMMY_BYTES];
//     return ret;
// }

// static float bmm350_calc_heading_degree(float mag_x, float mag_y)
// {
//     float heading = atan2f(mag_y, mag_x) * RAD_TO_DEGREE;

//     if (heading < 0.0f) {
//         heading += 360.0f;
//     } else if (heading >= 360.0f) {
//         heading -= 360.0f;
//     }

//     return heading;
// }

// typedef struct {
//     bool initialized;
//     float min_x;
//     float max_x;
//     float min_y;
//     float max_y;
//     float filtered_sin;
//     float filtered_cos;
// } bmm350_heading_filter_t;

// static void bmm350_heading_filter_reset(bmm350_heading_filter_t *filter)
// {
//     filter->initialized = false;
//     filter->min_x = 1000000.0f;
//     filter->max_x = -1000000.0f;
//     filter->min_y = 1000000.0f;
//     filter->max_y = -1000000.0f;
//     filter->filtered_sin = 0.0f;
//     filter->filtered_cos = 1.0f;
// }

// static void bmm350_heading_filter_update_calibration(bmm350_heading_filter_t *filter, float mag_x, float mag_y)
// {
//     filter->min_x = fminf(filter->min_x, mag_x);
//     filter->max_x = fmaxf(filter->max_x, mag_x);
//     filter->min_y = fminf(filter->min_y, mag_y);
//     filter->max_y = fmaxf(filter->max_y, mag_y);
// }

// static bool bmm350_heading_filter_get_calibrated_xy(const bmm350_heading_filter_t *filter,
//                                                     float mag_x,
//                                                     float mag_y,
//                                                     float *cal_x,
//                                                     float *cal_y)
// {
//     float range_x = filter->max_x - filter->min_x;
//     float range_y = filter->max_y - filter->min_y;

//     if ((range_x < 5.0f) || (range_y < 5.0f)) {
//         return false;
//     }

//     float offset_x = (filter->max_x + filter->min_x) * 0.5f;
//     float offset_y = (filter->max_y + filter->min_y) * 0.5f;
//     float scale_x = (range_x + range_y) / (2.0f * range_x);
//     float scale_y = (range_x + range_y) / (2.0f * range_y);

//     *cal_x = (mag_x - offset_x) * scale_x;
//     *cal_y = (mag_y - offset_y) * scale_y;
//     return true;
// }

// static float bmm350_heading_filter_apply(bmm350_heading_filter_t *filter, float heading_degree)
// {
//     float heading_rad = heading_degree * DEGREE_TO_RAD;
//     float heading_sin = sinf(heading_rad);
//     float heading_cos = cosf(heading_rad);

//     if (!filter->initialized) {
//         filter->filtered_sin = heading_sin;
//         filter->filtered_cos = heading_cos;
//         filter->initialized = true;
//     } else {
//         filter->filtered_sin += BMM350_HEADING_FILTER_ALPHA * (heading_sin - filter->filtered_sin);
//         filter->filtered_cos += BMM350_HEADING_FILTER_ALPHA * (heading_cos - filter->filtered_cos);
//     }

//     return bmm350_calc_heading_degree(filter->filtered_cos, filter->filtered_sin);
// }

// static esp_err_t bmm350_test_loop(i2c_master_bus_handle_t i2c_bus)
// {
//     i2c_master_dev_handle_t bmm350_i2c_dev = NULL;
//     i2c_device_config_t bmm350_i2c_cfg = {
//         .dev_addr_length = I2C_ADDR_BIT_LEN_7,
//         .device_address = BMM350_I2C_ADSEL_SET_LOW,
//         .scl_speed_hz = 100000,
//         .scl_wait_us = 0,
//         .flags = {
//             .disable_ack_check = 0,
//         },
//     };

//     ESP_ERROR_CHECK(i2c_master_bus_add_device(i2c_bus, &bmm350_i2c_cfg, &bmm350_i2c_dev));

//     struct bmm350_dev bmm350 = {
//         .intf_ptr = bmm350_i2c_dev,
//         .read = bmm350_i2c_read,
//         .write = bmm350_i2c_write,
//         .delay_us = bmm350_delay_us,
//     };

//     uint8_t dummy0 = 0;
//     uint8_t dummy1 = 0;
//     uint8_t raw_chip_id = 0;
//     esp_err_t raw_ret = bmm350_read_chip_id_raw(bmm350_i2c_dev, &dummy0, &dummy1, &raw_chip_id);
//     ESP_LOGI(BMM350_TAG, "BMM350 raw chip id: %s, dummy=[0x%02X 0x%02X], id=0x%02X",
//              esp_err_to_name(raw_ret), dummy0, dummy1, raw_chip_id);

//     ESP_LOGI(BMM350_TAG, "BMM350 init start");
//     int8_t rslt = bmm350_init(&bmm350);
//     ESP_LOGI(BMM350_TAG, "BMM350 init done: %d", rslt);

//     if (bmm350_check_result("bmm350_init", rslt) != ESP_OK) {
//         ESP_LOGE(BMM350_TAG, "BMM350 init failed after retries, continue other tests");
//         i2c_master_bus_rm_device(bmm350_i2c_dev);
//         return ESP_FAIL;
//     }
//     ESP_LOGI(BMM350_TAG, "BMM350 initialized, chip_id=0x%02X", bmm350.chip_id);

//     struct bmm350_pmu_cmd_status_0 pmu_cmd_status = {0};
//     rslt = bmm350_get_pmu_cmd_status_0(&pmu_cmd_status, &bmm350);
//     ESP_ERROR_CHECK(bmm350_check_result("bmm350_get_pmu_cmd_status_0", rslt));
//     ESP_LOGI(BMM350_TAG, "PMU busy=%u normal=%u illegal=%u cmd=0x%02X",
//              pmu_cmd_status.pmu_cmd_busy,
//              pmu_cmd_status.pwr_mode_is_normal,
//              pmu_cmd_status.cmd_is_illegal,
//              pmu_cmd_status.pmu_cmd_value);

//     uint8_t err_reg = 0;
//     rslt = bmm350_get_regs(BMM350_REG_ERR_REG, &err_reg, 1, &bmm350);
//     ESP_ERROR_CHECK(bmm350_check_result("bmm350_get_regs(ERR)", rslt));
//     ESP_LOGI(BMM350_TAG, "ERR_REG=0x%02X", err_reg);

//     rslt = bmm350_set_odr_performance(BMM350_DATA_RATE_100HZ, BMM350_AVERAGING_4, &bmm350);
//     ESP_ERROR_CHECK(bmm350_check_result("bmm350_set_odr_performance", rslt));

//     rslt = bmm350_set_powermode(BMM350_NORMAL_MODE, &bmm350);
//     ESP_ERROR_CHECK(bmm350_check_result("bmm350_set_powermode(NORMAL)", rslt));
//     ESP_LOGI(BMM350_TAG, "BMM350 normal mode started");

//     bmm350_heading_filter_t heading_filter;
//     bmm350_heading_filter_reset(&heading_filter);
//     int64_t calibration_start_ms = esp_log_timestamp();
//     bool calibration_done = false;
//     ESP_LOGI(BMM350_TAG, "Rotate board horizontally for %d ms to calibrate heading",
//              BMM350_CALIBRATION_TIME_MS);

//     while (1) {
//         struct bmm350_mag_temp_data mag_temp_data = {0};
//         rslt = bmm350_get_compensated_mag_xyz_temp_data(&mag_temp_data, &bmm350);
//         if (rslt == BMM350_OK) {
//             bmm350_heading_filter_update_calibration(&heading_filter, mag_temp_data.x, mag_temp_data.y);

//             int64_t elapsed_ms = esp_log_timestamp() - calibration_start_ms;
//             if (!calibration_done && (elapsed_ms >= BMM350_CALIBRATION_TIME_MS)) {
//                 calibration_done = true;
//                 ESP_LOGI(BMM350_TAG,
//                          "Calibration done: x[min=%.2f max=%.2f] y[min=%.2f max=%.2f]",
//                          heading_filter.min_x,
//                          heading_filter.max_x,
//                          heading_filter.min_y,
//                          heading_filter.max_y);
//             }

//             float raw_heading_degree = bmm350_calc_heading_degree(mag_temp_data.x, mag_temp_data.y);
//             float cal_x = mag_temp_data.x;
//             float cal_y = mag_temp_data.y;
//             bool calibrated = bmm350_heading_filter_get_calibrated_xy(&heading_filter,
//                                                                       mag_temp_data.x,
//                                                                       mag_temp_data.y,
//                                                                       &cal_x,
//                                                                       &cal_y);
//             float calibrated_heading_degree = bmm350_calc_heading_degree(cal_x, cal_y);
//             float filtered_heading_degree = bmm350_heading_filter_apply(&heading_filter,
//                                                                         calibrated_heading_degree);

//             if (!calibration_done) {
//                 ESP_LOGI(BMM350_TAG,
//                          "CAL[%lld/%d ms] RAW %.1f | range x=%.1f y=%.1f | MAG[uT] x=%.3f y=%.3f z=%.3f",
//                          elapsed_ms,
//                          BMM350_CALIBRATION_TIME_MS,
//                          raw_heading_degree,
//                          heading_filter.max_x - heading_filter.min_x,
//                          heading_filter.max_y - heading_filter.min_y,
//                          mag_temp_data.x,
//                          mag_temp_data.y,
//                          mag_temp_data.z);
//             } else {
//                 ESP_LOGI(BMM350_TAG,
//                          "HEADING[deg] raw=%.1f cal=%.1f smooth=%.1f %s | MAG[uT] x=%.3f y=%.3f z=%.3f | TEMP[C] %.3f",
//                          raw_heading_degree,
//                          calibrated_heading_degree,
//                          filtered_heading_degree,
//                          calibrated ? "" : "(uncal)",
//                          mag_temp_data.x,
//                          mag_temp_data.y,
//                          mag_temp_data.z,
//                          mag_temp_data.temperature);
//             }
//         } else {
//             ESP_LOGE(BMM350_TAG, "Read mag failed: %d", rslt);
//         }

//         vTaskDelay(pdMS_TO_TICKS(500));
//     }
// }

// /*
//  * ============================================================================
//  * BMI270 SPI TEST REFERENCE
//  * ----------------------------------------------------------------------------
//  * Keep this block for debugging the BMI270 SPI path. The current app_main() uses
//  * the I2C test flow below, so these helpers are intentionally not called unless
//  * the SPI test calls in app_main() are manually re-enabled.
//  * ============================================================================
//  */
// static uint8_t bmi270_spi_bitbang_transfer(uint8_t data, bool mode3)
// {
//     uint8_t rx = 0;

//     for (int bit = 7; bit >= 0; bit--) {
//         gpio_set_level(BSP_BMI270_SDA, (data >> bit) & 0x01);
//         esp_rom_delay_us(2);

//         if (mode3) {
//             gpio_set_level(BSP_BMI270_SCL, 0);
//             esp_rom_delay_us(2);
//             gpio_set_level(BSP_BMI270_SCL, 1);
//         } else {
//             gpio_set_level(BSP_BMI270_SCL, 1);
//             esp_rom_delay_us(2);
//         }

//         rx = (rx << 1) | gpio_get_level(BSP_BMI270_SDO);
//         esp_rom_delay_us(2);

//         if (!mode3) {
//             gpio_set_level(BSP_BMI270_SCL, 0);
//         }
//         esp_rom_delay_us(2);
//     }

//     return rx;
// }

// static void bmi270_spi_bitbang_begin(bool mode3)
// {
//     gpio_config_t spi_gpio_config = {
//         .pin_bit_mask = BIT64(BSP_BMI270_SCL) | BIT64(BSP_BMI270_SDA) | BIT64(BSP_BMI270_CS),
//         .mode = GPIO_MODE_OUTPUT,
//         .pull_up_en = GPIO_PULLUP_DISABLE,
//         .pull_down_en = GPIO_PULLDOWN_DISABLE,
//         .intr_type = GPIO_INTR_DISABLE,
//     };
//     ESP_ERROR_CHECK(gpio_config(&spi_gpio_config));

//     gpio_config_t miso_config = {
//         .pin_bit_mask = BIT64(BSP_BMI270_SDO),
//         .mode = GPIO_MODE_INPUT,
//         .pull_up_en = GPIO_PULLUP_DISABLE,
//         .pull_down_en = GPIO_PULLDOWN_DISABLE,
//         .intr_type = GPIO_INTR_DISABLE,
//     };
//     ESP_ERROR_CHECK(gpio_config(&miso_config));

//     gpio_set_level(BSP_BMI270_CS, 1);
//     gpio_set_level(BSP_BMI270_SCL, mode3 ? 1 : 0);
//     gpio_set_level(BSP_BMI270_SDA, 0);
//     esp_rom_delay_us(10);
// }

// static esp_err_t bmi270_spi_read_reg(uint8_t reg, uint8_t *data, size_t len)
// {
//     if (data == NULL || len == 0) {
//         return ESP_ERR_INVALID_ARG;
//     }

//     constexpr bool mode3 = false;
//     gpio_set_level(BSP_BMI270_CS, 0);
//     esp_rom_delay_us(4);
//     bmi270_spi_bitbang_transfer(reg | BMI270_SPI_READ_MSK, mode3);
//     bmi270_spi_bitbang_transfer(0x00, mode3);
//     for (size_t i = 0; i < len; i++) {
//         data[i] = bmi270_spi_bitbang_transfer(0x00, mode3);
//     }
//     gpio_set_level(BSP_BMI270_CS, 1);
//     esp_rom_delay_us(4);

//     return ESP_OK;
// }

// static esp_err_t bmi270_spi_write_reg(uint8_t reg, const uint8_t *data, size_t len)
// {
//     if (data == NULL || len == 0) {
//         return ESP_ERR_INVALID_ARG;
//     }

//     constexpr bool mode3 = false;
//     gpio_set_level(BSP_BMI270_CS, 0);
//     esp_rom_delay_us(4);
//     bmi270_spi_bitbang_transfer(reg & ~BMI270_SPI_READ_MSK, mode3);
//     for (size_t i = 0; i < len; i++) {
//         bmi270_spi_bitbang_transfer(data[i], mode3);
//     }
//     gpio_set_level(BSP_BMI270_CS, 1);
//     esp_rom_delay_us(4);

//     return ESP_OK;
// }

// static void bmi270_spi_bitbang_probe(bool mode3)
// {
//     bmi270_spi_bitbang_begin(mode3);

//     gpio_set_level(BSP_BMI270_CS, 0);
//     esp_rom_delay_us(10);
//     uint8_t rx_addr = bmi270_spi_bitbang_transfer(0x80, mode3);
//     uint8_t rx_dummy = bmi270_spi_bitbang_transfer(0x00, mode3);
//     uint8_t chip_id = bmi270_spi_bitbang_transfer(0x00, mode3);
//     gpio_set_level(BSP_BMI270_CS, 1);

//     ESP_LOGI(TAG, "BMI270 SPI bitbang mode%d: rx_addr=0x%02X rx_dummy=0x%02X chip_id=0x%02X",
//              mode3 ? 3 : 0, rx_addr, rx_dummy, chip_id);
// }

// static esp_err_t bmi270_spi_upload_config(void)
// {
//     uint8_t data = 0;

//     for (uint32_t file_index = 0; file_index < BMI270_CONFIG_FILE_SIZE; file_index += BMI270_FILE_WRITE_LEN) {
//         uint8_t write_addr[2] = {
//             (uint8_t)((file_index / 2) & 0x0F),
//             (uint8_t)((file_index / 2) >> 4),
//         };

//         ESP_RETURN_ON_ERROR(bmi270_spi_write_reg(BMI270_INIT_ADDR_0_REG, write_addr, sizeof(write_addr)),
//                             TAG, "Set BMI270 config address failed");
//         ESP_RETURN_ON_ERROR(bmi270_spi_write_reg(BMI270_INIT_DATA_REG, &bmi270_config_file[file_index],
//                                                  BMI270_FILE_WRITE_LEN),
//                             TAG, "Upload BMI270 config chunk failed");
//     }

//     data = 1;
//     ESP_RETURN_ON_ERROR(bmi270_spi_write_reg(BMI270_INIT_CTRL_REG, &data, 1),
//                         TAG, "Enable BMI270 config load failed");

//     for (int retry = 0; retry < BMI270_STATUS_CHECK_CNT; retry++) {
//         ESP_RETURN_ON_ERROR(bmi270_spi_read_reg(BMI270_INTERNAL_STATUS_REG, &data, 1),
//                             TAG, "Read BMI270 init status failed");
//         ESP_LOGI(TAG, "BMI270 internal status: 0x%02X", data);
//         if (data == BMI270_STATUS_INIT_OK) {
//             return ESP_OK;
//         }
//         vTaskDelay(pdMS_TO_TICKS(BMI270_STATUS_CHECK_PERIOD_MS));
//     }

//     return ESP_ERR_TIMEOUT;
// }

// static esp_err_t bmi270_spi_init(void)
// {
//     uint8_t data = 0;

//     bmi270_spi_bitbang_begin(false);
//     ESP_RETURN_ON_ERROR(bmi270_spi_read_reg(BMI270_CHIP_ID_REG, &data, 1), TAG, "Read BMI270 chip id failed");
//     ESP_LOGI(TAG, "BMI270 SPI chip_id before init: 0x%02X", data);
//     ESP_RETURN_ON_FALSE(data == BMI270_CHIP_ID, ESP_ERR_NOT_FOUND, TAG, "Unexpected BMI270 chip id");

//     data = BMI270_CMD_SOFT_RESET;
//     ESP_RETURN_ON_ERROR(bmi270_spi_write_reg(BMI270_CMD_REG, &data, 1), TAG, "BMI270 soft reset failed");
//     vTaskDelay(pdMS_TO_TICKS(BMI270_SOFT_RESET_TIME_MS));

//     bmi270_spi_bitbang_begin(false);
//     ESP_RETURN_ON_ERROR(bmi270_spi_read_reg(BMI270_CHIP_ID_REG, &data, 1), TAG, "Read BMI270 chip id after reset failed");
//     ESP_LOGI(TAG, "BMI270 SPI chip_id after reset: 0x%02X", data);

//     ESP_RETURN_ON_ERROR(bmi270_spi_read_reg(BMI270_PWR_CONF_REG, &data, 1), TAG, "Read BMI270 power config failed");
//     data &= ~BIT0;
//     ESP_RETURN_ON_ERROR(bmi270_spi_write_reg(BMI270_PWR_CONF_REG, &data, 1), TAG, "Disable BMI270 advanced power save failed");
//     vTaskDelay(pdMS_TO_TICKS(BMI270_POWER_ON_TIME_MS));

//     ESP_RETURN_ON_ERROR(bmi270_spi_read_reg(BMI270_INIT_CTRL_REG, &data, 1), TAG, "Read BMI270 init ctrl failed");
//     data &= ~BIT0;
//     ESP_RETURN_ON_ERROR(bmi270_spi_write_reg(BMI270_INIT_CTRL_REG, &data, 1), TAG, "Disable BMI270 config load failed");

//     ESP_RETURN_ON_ERROR(bmi270_spi_upload_config(), TAG, "BMI270 config upload failed");

//     data = BMI270_ACC_EN_MSK | BMI270_GYR_EN_MSK | BMI270_TEMP_EN_MSK;
//     ESP_RETURN_ON_ERROR(bmi270_spi_write_reg(BMI270_PWR_CTRL_REG, &data, 1), TAG, "Enable BMI270 sensors failed");

//     ESP_RETURN_ON_ERROR(bmi270_spi_read_reg(BMI270_ACC_CONF_REG, &data, 1), TAG, "Read BMI270 acc conf failed");
//     data = (data & BMI270_ODR_MSK) | BMI270_ACC_ODR_100_HZ;
//     ESP_RETURN_ON_ERROR(bmi270_spi_write_reg(BMI270_ACC_CONF_REG, &data, 1), TAG, "Set BMI270 acc ODR failed");

//     data = BMI270_ACC_RANGE_4_G;
//     ESP_RETURN_ON_ERROR(bmi270_spi_write_reg(BMI270_ACC_RANGE_REG, &data, 1), TAG, "Set BMI270 acc range failed");

//     ESP_RETURN_ON_ERROR(bmi270_spi_read_reg(BMI270_GYR_CONF_REG, &data, 1), TAG, "Read BMI270 gyro conf failed");
//     data = (data & BMI270_ODR_MSK) | BMI270_GYR_ODR_100_HZ;
//     ESP_RETURN_ON_ERROR(bmi270_spi_write_reg(BMI270_GYR_CONF_REG, &data, 1), TAG, "Set BMI270 gyro ODR failed");

//     ESP_RETURN_ON_ERROR(bmi270_spi_read_reg(BMI270_GYR_RANGE_REG, &data, 1), TAG, "Read BMI270 gyro range failed");
//     data = (data & BMI270_GYR_RANGE_MSK) | BMI270_GYR_RANGE_1000_DPS;
//     ESP_RETURN_ON_ERROR(bmi270_spi_write_reg(BMI270_GYR_RANGE_REG, &data, 1), TAG, "Set BMI270 gyro range failed");

//     return ESP_OK;
// }

// static esp_err_t bmi270_spi_read_motion(float *ax, float *ay, float *az, float *gx, float *gy, float *gz)
// {
//     uint8_t data[BMI270_RAW_DATA_READ_LEN] = {0};

//     ESP_RETURN_ON_ERROR(bmi270_spi_read_reg(BMI270_ACC_X_LSB_REG, data, sizeof(data)), TAG, "Read BMI270 acc failed");
//     constexpr float acc_sensitivity = (float)INT16_MAX / 4.0f;
//     *ax = ((int16_t)(data[1] << 8 | data[0])) / acc_sensitivity;
//     *ay = ((int16_t)(data[3] << 8 | data[2])) / acc_sensitivity;
//     *az = ((int16_t)(data[5] << 8 | data[4])) / acc_sensitivity;

//     ESP_RETURN_ON_ERROR(bmi270_spi_read_reg(BMI270_GYR_X_LSB_REG, data, sizeof(data)), TAG, "Read BMI270 gyro failed");
//     constexpr float gyro_sensitivity = (float)INT16_MAX / 1000.0f;
//     *gx = ((int16_t)(data[1] << 8 | data[0])) / gyro_sensitivity;
//     *gy = ((int16_t)(data[3] << 8 | data[2])) / gyro_sensitivity;
//     *gz = ((int16_t)(data[5] << 8 | data[4])) / gyro_sensitivity;

//     return ESP_OK;
// }

// static void bmi270_spi_test_loop(void)
// {
//     esp_err_t ret = bmi270_spi_init();
//     if (ret != ESP_OK) {
//         ESP_LOGE(TAG, "BMI270 SPI init failed: %s", esp_err_to_name(ret));
//         return;
//     }

//     ESP_LOGI(TAG, "BMI270 SPI init OK");
//     while (1) {
//         float ax = 0;
//         float ay = 0;
//         float az = 0;
//         float gx = 0;
//         float gy = 0;
//         float gz = 0;

//         ret = bmi270_spi_read_motion(&ax, &ay, &az, &gx, &gy, &gz);
//         if (ret == ESP_OK) {
//             ESP_LOGI(TAG, "SPI ACC[g] x=%.3f y=%.3f z=%.3f | GYRO[dps] x=%.3f y=%.3f z=%.3f",
//                      ax, ay, az, gx, gy, gz);
//         } else {
//             ESP_LOGE(TAG, "BMI270 SPI read failed: %s", esp_err_to_name(ret));
//         }
//         vTaskDelay(pdMS_TO_TICKS(500));
//     }
// }
// /* ========================== END BMI270 SPI TEST ========================== */

// extern "C" void app_main(void)
// {
//     gpio_config_t lcd_cs_config = {
//         .pin_bit_mask = BIT64(BSP_LCD_CS),
//         .mode = GPIO_MODE_OUTPUT,
//         .pull_up_en = GPIO_PULLUP_ENABLE,
//         .pull_down_en = GPIO_PULLDOWN_DISABLE,
//         .intr_type = GPIO_INTR_DISABLE,
//     };
//     ESP_ERROR_CHECK(gpio_config(&lcd_cs_config));
//     ESP_ERROR_CHECK(gpio_set_level(BSP_LCD_CS, 1));

//     gpio_config_t bmi_mode_config = {
//         .pin_bit_mask = BIT64(BSP_BMI270_CS) | BIT64(BSP_BMI270_SDO),
//         .mode = GPIO_MODE_INPUT,
//         .pull_up_en = GPIO_PULLUP_DISABLE,
//         .pull_down_en = GPIO_PULLDOWN_DISABLE,
//         .intr_type = GPIO_INTR_DISABLE,
//     };
//     ESP_ERROR_CHECK(gpio_config(&bmi_mode_config));

//     void *pmu = bsp_axp2101_init();
//     ESP_ERROR_CHECK(pmu == NULL ? ESP_FAIL : ESP_OK);
//     ESP_ERROR_CHECK(bsp_axp2101_reset_bldo1(pmu) ? ESP_OK : ESP_FAIL);

//     esp_err_t io_expander_ret = bsp_io_expander_init();
//     if (io_expander_ret != ESP_OK) {
//         ESP_LOGW(TAG, "IO expander init failed: %s. Continue sensor I2C test.",
//                  esp_err_to_name(io_expander_ret));
//     }

//     ESP_LOGI(TAG, "BMI mode pins after power: CS=%d SDO=%d",
//              gpio_get_level(BSP_BMI270_CS), gpio_get_level(BSP_BMI270_SDO));

//     i2c_master_bus_handle_t i2c_bus = bsp_i2c_get_handle();
//     ESP_ERROR_CHECK(i2c_bus == NULL ? ESP_FAIL : ESP_OK);
//     scan_i2c_bus(i2c_bus);

//     esp_err_t bmm350_ret = bmm350_test_loop(i2c_bus);
//     if (bmm350_ret != ESP_OK) {
//         ESP_LOGW(BMM350_TAG, "Skip BMM350 loop and continue BMI270 test");
//     }

//     bmi270_handle_t *bmi270 = NULL;
//     uint8_t active_addr = BMI270_I2C_ADDRESS_L;
//     const uint8_t addr_list[] = {
//         BMI270_I2C_ADDRESS_L,
//         BMI270_I2C_ADDRESS_H,
//     };

//     for (size_t i = 0; i < sizeof(addr_list); i++) {
//         esp_err_t probe_ret = i2c_master_probe(i2c_bus, addr_list[i], 100);
//         ESP_LOGI(TAG, "I2C probe 0x%02X: %s", addr_list[i], esp_err_to_name(probe_ret));
//         if (probe_ret != ESP_OK) {
//             continue;
//         }

//         const bmi270_driver_config_t driver_config = {
//             .addr = addr_list[i],
//             .interface = BMI270_USE_I2C,
//             .i2c_bus = i2c_bus,
//         };

//         esp_err_t ret = bmi270_create(&driver_config, &bmi270);
//         if (ret == ESP_OK) {
//             active_addr = addr_list[i];
//             break;
//         }

//         ESP_LOGW(TAG, "BMI270 not found at 0x%02X: %s", addr_list[i], esp_err_to_name(ret));
//     }

//     if (bmi270 == NULL) {
//         ESP_LOGE(TAG, "BMI270 not found by I2C. Tested 0x68 and 0x69.");

//         /*
//          * SPI test reference:
//          * Re-enable these calls if you need to verify the SPI path again.
//          *
//          * ESP_LOGI(TAG, "Try BMI270 bitbang SPI probe on CS=%d SCLK=%d MOSI=%d MISO=%d",
//          *          BSP_BMI270_CS, BSP_BMI270_SCL, BSP_BMI270_SDA, BSP_BMI270_SDO);
//          * bmi270_spi_bitbang_probe(false);
//          * bmi270_spi_bitbang_probe(true);
//          * bmi270_spi_test_loop();
//          */
//         while (1) {
//             vTaskDelay(pdMS_TO_TICKS(1000));
//         }
//     }

//     uint8_t chip_id = 0;
//     ESP_ERROR_CHECK(bmi270_get_chip_id(bmi270, &chip_id));
//     ESP_LOGI(TAG, "BMI270 found at 0x%02X, chip_id=0x%02X", active_addr, chip_id);

//     const bmi270_config_t bmi270_config = {
//         .acce_odr = BMI270_ACC_ODR_100_HZ,
//         .acce_range = BMI270_ACC_RANGE_4_G,
//         .gyro_odr = BMI270_GYR_ODR_100_HZ,
//         .gyro_range = BMI270_GYR_RANGE_1000_DPS,
//     };
//     ESP_ERROR_CHECK(bmi270_start(bmi270, &bmi270_config));

//     while (1) {
//         float ax = 0;
//         float ay = 0;
//         float az = 0;
//         float gx = 0;
//         float gy = 0;
//         float gz = 0;

//         esp_err_t ret = bmi270_get_acce_data(bmi270, &ax, &ay, &az);
//         if (ret != ESP_OK) {
//             ESP_LOGE(TAG, "Read accelerometer failed: %s", esp_err_to_name(ret));
//             vTaskDelay(pdMS_TO_TICKS(1000));
//             continue;
//         }

//         ret = bmi270_get_gyro_data(bmi270, &gx, &gy, &gz);
//         if (ret != ESP_OK) {
//             ESP_LOGE(TAG, "Read gyroscope failed: %s", esp_err_to_name(ret));
//             vTaskDelay(pdMS_TO_TICKS(1000));
//             continue;
//         }

//         ESP_LOGI(TAG, "ACC[g] x=%.3f y=%.3f z=%.3f | GYRO[dps] x=%.3f y=%.3f z=%.3f",
//                  ax, ay, az, gx, gy, gz);
//         vTaskDelay(pdMS_TO_TICKS(500));
//     }
// }
