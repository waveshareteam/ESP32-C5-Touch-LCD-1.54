idf_component_register(
    SRCS "main.cpp"
    INCLUDE_DIRS "."
    REQUIRES esp32_c5_touch_lcd_1_54 fatfs esp_driver_spi
)
