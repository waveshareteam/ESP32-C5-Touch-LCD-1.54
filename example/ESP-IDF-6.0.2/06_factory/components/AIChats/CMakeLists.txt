set(PROJ_SRC ${CMAKE_CURRENT_LIST_DIR})

file(GLOB_RECURSE PROJ_SRCS_C ${PROJ_SRC}/*.c)
file(GLOB_RECURSE PROJ_SRCS_CPP ${PROJ_SRC}/*.cpp)

idf_component_register(
    SRCS  ${PROJ_SRCS_C} ${PROJ_SRCS_CPP}
    INCLUDE_DIRS ${PROJ_SRC}
    REQUIRES brookesia_core app_update
    PRIV_REQUIRES bsp_extra
)

# Use the factory bootloader and partition table, not the standalone XiaoZhi ones.
function(register_xiaozhi_image partition filename)
    set(src "${CMAKE_CURRENT_LIST_DIR}/firmware/${filename}")
    partition_table_get_partition_info(limit "--partition-name ${partition}" "size")
    file(SIZE "${src}" bytes)
    if(NOT limit OR bytes GREATER limit OR bytes EQUAL 0)
        message(FATAL_ERROR "Invalid size for ${filename} in ${partition}")
    endif()
    idf_build_get_property(out_dir BUILD_DIR)
    configure_file("${src}" "${out_dir}/${filename}" COPYONLY)
    esptool_py_flash_to_partition(flash "${partition}" "${out_dir}/${filename}")
endfunction()

register_xiaozhi_image(ota_0 xiaozhi.bin)
register_xiaozhi_image(assets generated_assets.bin)

set_source_files_properties(
    ${PROJ_SRCS_CPP}
    PROPERTIES
        COMPILE_FLAGS "-Wno-missing-field-initializers"
)
