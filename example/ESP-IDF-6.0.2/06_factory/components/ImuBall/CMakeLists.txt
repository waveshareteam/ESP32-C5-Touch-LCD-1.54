file(GLOB_RECURSE IMU_BALL_SRCS "*.cpp" "assets/*.c")

idf_component_register(
    SRCS ${IMU_BALL_SRCS}
    INCLUDE_DIRS "."
    REQUIRES brookesia_core motion_sensor esp32_c5_touch_lcd_1_54
)

set_source_files_properties(${IMU_BALL_SRCS} PROPERTIES
    COMPILE_FLAGS "-Wno-missing-field-initializers"
)
