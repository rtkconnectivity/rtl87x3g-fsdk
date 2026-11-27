#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#
#
message([STATUS] "[APP]LVGL rtl87x3g cmake start build")
set(CMAKE_EXECUTABLE_SUFFIX ".elf")
enable_language(ASM)

# LV_CONF_PATH is not set; rely on LV_CONF_INCLUDE_SIMPLE + include path instead.
set(LV_CONF_PATH "" CACHE STRING "LVGL configuration file path" FORCE)
set(LV_CONF_DIR "${CMAKE_SOURCE_DIR}/board/evb/lvgl_rtl87x3g/src/ports/lvglv9_port" CACHE STRING "" FORCE)

add_executable(LVGL)
set(build_target_list ${build_target_list} "LVGL" CACHE INTERNAL "build target list")

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path})
file(GLOB OUT_FILES   ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/*MP*.bin)
if(NOT "${OUT_FILES}" STREQUAL "")
file(REMOVE ${OUT_FILES})
endif()
endif()

set_target_properties(LVGL PROPERTIES
                      ARCHIVE_OUTPUT_DIRECTORY ${lib_output_path}
                      LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
                      RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
                      OUTPUT_NAME lvgl_demo_${build_bank})


#remove to sdk/bin
target_link_libraries(LVGL
                      PUBLIC ${lib_rom}
                      PUBLIC ${lib_upperstack}
                      PUBLIC halLib
                      PUBLIC filesystemLib
                      PUBLIC sysmLib
                      PUBLIC romLib
                      PUBLIC upperstackLib
                      PUBLIC lvgl
                      PUBLIC lvgl_demos
                      PUBLIC lvgl_examples
                      )
if(compile_lib)

target_link_libraries(LVGL
                      PUBLIC ${halLib_link}
                      PUBLIC ${filesystemLib_link}
                      PUBLIC ${sysmLib_link}
                      # prebuilt-lib SDK: libm is not pulled in by halLib as in the source build
                      PUBLIC m
                      )
else()
#  target_link_libraries(LVGL      PUBLIC malluesLib)
endif()
#preinclude kconfig.h
target_precompile_headers(LVGL PRIVATE  ${kconfig_header_dir_path}/config.h)
target_include_directories(LVGL PRIVATE ${kconfig_header_dir_path})
target_compile_definitions(LVGL PRIVATE CONFIG_REALTEK_APP_LVGL_DEMO_SUPPORT=1)

if(CONFIG_RTL87X3G)
target_compile_definitions(LVGL PRIVATE TARGET_RTL8773G=1
                                          CONFIG_SOC_SERIES_RTL87X3G=1)
else()
target_compile_definitions(LVGL PRIVATE TARGET_RTL8773E=1
                                          CONFIG_SOC_SERIES_RTL8773E=1)
endif()
target_compile_definitions(LVGL PRIVATE
    LV_KCONFIG_IGNORE
    SUPPORT_ACCESS_SHM=1
    LV_CONF_INCLUDE_SIMPLE
    PRE_UPPERSTACK=1
    LV_LVGL_H_INCLUDE_SIMPLE
)
# LVGL disable thorvg
target_compile_definitions(LVGL PRIVATE LV_CONF_BUILD_DISABLE_THORVG_INTERNAL)

#include directory for board.h config.h
target_include_directories(LVGL PUBLIC ../)
target_include_directories(LVGL PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
if(NOT CONFIG_RTL87X3G)
target_include_directories(LVGL PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../inc/rtl87x3ep)
endif()
target_include_directories(LVGL PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../mdk)


#sdk/inc/app
target_include_directories(LVGL PRIVATE ${sdk_app_dir_path})

target_compile_definitions(LVGL PUBLIC RAM_TYPE_DATA_ON=0)

#boot file
target_sources(LVGL
               PRIVATE ${realtek_start_up_boot_file}
               PRIVATE ${arm_start_up_boot_file})
set_property(SOURCE ${arm_start_up_boot_file} PROPERTY LANGUAGE C)

#generate version.h for app
set(version_path ${CMAKE_CURRENT_SOURCE_DIR}/../version.h)
generate_version("lvgl_app" ${version_path})


#set link script
if(CONFIG_RTL87X3G)
generate_ldscript("${CMAKE_CURRENT_SOURCE_DIR}/app_rtl87x3g.ld" LVGL)
else()
generate_ldscript("${CMAKE_CURRENT_SOURCE_DIR}/app.ld" LVGL)
endif()

#app link option
set(LINK_FLAGS "-fdata-sections -ffunction-sections -Wl,--gc-sections")
set(EXTRA_LINK_FLAGS "-Wl,-Map=${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/lvgl_demo_${build_bank}.map,--cref,--no-warn-mismatch -specs=nosys.specs")
#app compile option
target_compile_options(LVGL PRIVATE
                    ${mcpu_arch}
                    ${mfpu_arch}
                    ${mfloat_arch}
                    ${march_arch}
                    -mthumb
                    -Wall
                    -Wno-parentheses
                    -Wno-unused-variable
                    -fdata-sections
                    -ffunction-sections
                    -std=gnu99)

target_link_options(LVGL
                    PRIVATE
                    ${mcpu_arch}
                    ${mfpu_arch}
                    ${mfloat_arch}
                    ${march_arch}
                    -mthumb
                    -Wall
                    -Wl,-Map=${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/lvgl_demo_${build_bank}.map
                    -fdata-sections
                    -ffunction-sections
                    -Wl,--gc-sections
                    -Wl,--cref
                    -specs=nosys.specs
                    -Wl,-wrap=malloc
                    -Wl,-wrap=calloc
                    -Wl,-wrap=free
                    -Wl,-wrap=memset_s
                    -Wl,-wrap=memcpy_s)

# post build
set(gcc_tool_path ${REALTEK_SDK_BASE_PATH}/tool/Gadgets/gcc_tool)
set(debug_table_tool_path ${REALTEK_SDK_BASE_PATH}/tool/Gadgets/build_debug_table_tool)

add_custom_command(TARGET  LVGL POST_BUILD
            WORKING_DIRECTORY  ${CMAKE_CURRENT_LIST_DIR}/bin/${bin_output_path}
            COMMAND ${CMAKE_OBJCOPY} -O ihex   ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/lvgl_demo_${build_bank}.elf  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/lvgl_demo_${build_bank}.hex
            COMMAND ${HEX2BIN_TOOL}  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/lvgl_demo_${build_bank}.hex ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/lvgl_demo_${build_bank}.bin
            COMMAND ${PREPEND_HEADER_TOOL} /app_code ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/lvgl_demo_${build_bank}.bin   /ecdsa ${gcc_tool_path}/../ecdsa_key.pem
            COMMAND ${PREPEND_HEADER_TOOL} /app_code ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/lvgl_demo_${build_bank}.bin   /mp_ini ${CMAKE_CURRENT_SOURCE_DIR}/../mdk/mp.ini
            COMMAND bash ${gcc_tool_path}/md5_generate.sh ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/lvgl_demo_${build_bank}_MP.bin ${version_path}
            )

if(NOT ((DEFINED IS_CI_CHECK_FLOW) AND IS_CI_CHECK_FLOW))
	add_custom_command(TARGET  LVGL POST_BUILD
            WORKING_DIRECTORY  ${CMAKE_CURRENT_LIST_DIR}/bin/${bin_output_path}
            COMMAND ${BUILD_DEBUG_TABLE_TOOL} --debug_dir ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path} --su_dir ${CMAKE_CURRENT_SOURCE_DIR}/../../../../build --out_dir ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
            COMMAND ${CMAKE_OBJDUMP} -D -S ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/lvgl_demo_${build_bank}.elf > ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/lvgl_demo_${build_bank}.disasm
            )
	message(STATUS "Debug files are being generated.")
endif()
