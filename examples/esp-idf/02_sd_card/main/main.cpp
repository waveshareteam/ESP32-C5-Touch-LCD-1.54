#include <cstdio>
#include <cstring>
#include "bsp/esp-bsp.h"
#include "driver/sdspi_host.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"

static const char *TAG = "sd_card_example";
static constexpr char MOUNT_POINT[] = "/sdcard";

static esp_err_t mount_sd_card(sdmmc_card_t **card)
{
    spi_bus_config_t bus = {};
    bus.mosi_io_num = BSP_SD_MOSI;
    bus.miso_io_num = BSP_SD_MISO;
    bus.sclk_io_num = BSP_SD_SCK;
    bus.quadwp_io_num = GPIO_NUM_NC;
    bus.quadhd_io_num = GPIO_NUM_NC;
    bus.max_transfer_sz = 4096;
    ESP_RETURN_ON_ERROR(spi_bus_initialize(BSP_LCD_SPI_NUM, &bus, SPI_DMA_CH_AUTO),
                        TAG, "Initialize TF SPI bus");

    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = BSP_LCD_SPI_NUM;
    sdspi_device_config_t slot = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot.host_id = BSP_LCD_SPI_NUM;
    slot.gpio_cs = BSP_SD_SPI_CS;

    esp_vfs_fat_sdmmc_mount_config_t mount = {};
    mount.format_if_mount_failed = false;
    mount.max_files = 5;
    mount.allocation_unit_size = 16 * 1024;
    return esp_vfs_fat_sdspi_mount(MOUNT_POINT, &host, &slot, &mount, card);
}

static esp_err_t test_file_read_write()
{
    static constexpr char PATH[] = "/sdcard/tf_test.txt";
    static constexpr char TEXT[] = "ESP32-C5 TF card read/write test OK!\n";

    FILE *file = fopen(PATH, "w");
    if (!file) return ESP_FAIL;
    size_t written = fwrite(TEXT, 1, strlen(TEXT), file);
    fclose(file);
    if (written != strlen(TEXT)) return ESP_FAIL;
    ESP_LOGI(TAG, "Write success: %s (%u bytes)", PATH, (unsigned)written);

    char buffer[96] = {};
    file = fopen(PATH, "r");
    if (!file) return ESP_FAIL;
    size_t read = fread(buffer, 1, sizeof(buffer) - 1, file);
    fclose(file);
    if (read != strlen(TEXT) || strcmp(buffer, TEXT) != 0) return ESP_FAIL;
    ESP_LOGI(TAG, "Read success: %s", buffer);
    return ESP_OK;
}

extern "C" void app_main(void)
{
    sdmmc_card_t *card = nullptr;
    ESP_ERROR_CHECK(mount_sd_card(&card));
    sdmmc_card_print_info(stdout, card);
    ESP_ERROR_CHECK(test_file_read_write());
    ESP_LOGI(TAG, "TF card test completed successfully");
}
