idf_component_register(
    SRCS "CompassApp.cpp" "assets/img_app_compass.c"
    INCLUDE_DIRS "."
    REQUIRES brookesia_core motion_sensor esp32_c5_touch_lcd_1_54 nvs_flash
)

set_source_files_properties("CompassApp.cpp" PROPERTIES
    COMPILE_FLAGS "-Wno-missing-field-initializers"
)
