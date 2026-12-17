cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(06_mp3_play)

# Both drivers expose driver/i2c_master.h but their 1.x manifests only require driver.
if(IDF_VERSION_MAJOR GREATER_EQUAL 6)
    foreach(component IN ITEMS waveshare__pcf85063a waveshare__custom_io_expander_ch32v003)
        idf_component_get_property(component_lib ${component} COMPONENT_LIB)
        target_link_libraries(${component_lib} PUBLIC idf::esp_driver_i2c)
    endforeach()
endif()

# Boost 0.3 uses variadic declarations deprecated in C++26.
idf_component_get_property(boost_lib espressif__esp-boost COMPONENT_LIB)
target_compile_options(${boost_lib} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:-std=gnu++23>")
