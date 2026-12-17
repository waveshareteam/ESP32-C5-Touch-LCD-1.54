file(GLOB_RECURSE MAIN_SRCS "*.cpp" "*.c")

idf_component_register(
    SRCS ${MAIN_SRCS}
    INCLUDE_DIRS "."
    REQUIRES brookesia_core app_music esp32_c5_touch_lcd_1_54
)

target_compile_options(${COMPONENT_LIB} PUBLIC -Wno-missing-field-initializers)
spiffs_create_partition_image(storage MP3 FLASH_IN_PROJECT)
