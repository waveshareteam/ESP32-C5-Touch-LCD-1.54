idf_component_register(
    SRCS "esp32_c5_touch_lcd_1_54.c" ${SRC_VER}
    INCLUDE_DIRS "include" "include/bsp"
    PRIV_INCLUDE_DIRS "priv_include"
    REQUIRES fatfs esp_driver_i2c esp_driver_i2s esp_driver_spi esp_driver_gpio esp_lcd custom_io_expander_ch32v003 pcf85063a bmi270
    PRIV_REQUIRES esp_timer spiffs esp_psram
)
