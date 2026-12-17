idf_component_register(
    SRCS SpecAnalyzer.cpp assets/img_app_specanalyzer.c
    INCLUDE_DIRS .
    REQUIRES esp32_c5_touch_lcd_1_54 esp-dsp
)

set_source_files_properties(
    SpecAnalyzer.cpp
    PROPERTIES
        COMPILE_FLAGS "-Wno-missing-field-initializers"
)
