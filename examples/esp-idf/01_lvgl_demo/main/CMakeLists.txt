idf_component_register(
    SRCS "main.cpp"
    INCLUDE_DIRS "."
    REQUIRES esp32_c5_touch_lcd_1_54 lvgl esp_driver_i2c
)
