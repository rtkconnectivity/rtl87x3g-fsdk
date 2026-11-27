#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#
message([STATUS] "[APP]dashboard cmake start build")
set(CMAKE_EXECUTABLE_SUFFIX ".elf")
enable_language(ASM)

# LV_CONF_PATH is not set; rely on LV_CONF_INCLUDE_SIMPLE + include path instead.
set(LV_CONF_PATH "" CACHE STRING "LVGL configuration file path" FORCE)
set(LV_CONF_DIR "${CMAKE_SOURCE_DIR}/src/sample/dashboard/lvglv9_port" CACHE STRING "" FORCE)

add_executable(dashboard)
set(build_target_list ${build_target_list} "dashboard" CACHE INTERNAL "build target list")

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path})
file(GLOB OUT_FILES   ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/*MP*.bin)
if(NOT "${OUT_FILES}" STREQUAL "")
file(REMOVE ${OUT_FILES})
endif()
endif()

set_target_properties(dashboard PROPERTIES
                      ARCHIVE_OUTPUT_DIRECTORY ${lib_output_path}
                      LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
                      RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
                      OUTPUT_NAME dashboard_${build_bank})
  
target_sources(dashboard PRIVATE ${REALTEK_SDK_BASE_PATH}/src/ble/profile/server/tps.c)
target_compile_definitions(dashboard PRIVATE
    CONFIG_REALTEK_GFPS_FEATURE_SUPPORT=1
    CONFIG_REALTEK_GFPS_SASS_SUPPORT=1
    CONFIG_REALTEK_GFPS_FINDER_SUPPORT=1
    CONFIG_REALTEK_GFPS_LE_DEVICE_SUPPORT=1
    CONFIG_REALTEK_GFPS_FEATURE_TEST_SUPPORT=0
)

#remove to sdk/bin
target_link_libraries(dashboard
    PUBLIC
    -Wl,--start-group
    audioLib
    btmLib
    gfpsLib
    filesystemLib
    sdLib
    bleMgrLib
    sysmLib
    ${lib_mijia_m3} #M: mijia lib
    mbedtlsLib
    consoleLib
    remoteLib
    bleAudioLib
    halLib
    romLib
    gapLib
    upperstackLib
    ${lib_gap} 
    ${lib_rom} 
    ${lib_upperstack}
    guiLib
    -Wl,--end-group
    m
)

if(CONFIG_REALTEK_APP_USE_LVGL_FOR_DASHBOARD)
target_link_libraries(dashboard
                      PUBLIC lvgl
                      PUBLIC lvgl_demos
                      PUBLIC lvgl_examples
                      )
endif()

if(compile_lib)

target_link_libraries(dashboard
                      PUBLIC ${audioLib_link}
                      PUBLIC ${btmLib_link}
                      PUBLIC ${halLib_link}
                      PUBLIC ${filesystemLib_link}
                      PUBLIC ${sdLib_link}
                      PUBLIC ${bleMgrLib_link}
                      PUBLIC ${sysmLib_link}
                      PUBLIC ${consoleLib_link}
                      PUBLIC ${remoteLib_link}
                      PUBLIC ${bleAudioLib_link}
                      PUBLIC ${malluesLib_link}
                      PUBLIC ${mbedtlsLib_link}
                      PUBLIC libm.a
                      )
else()
 target_link_libraries(dashboard      PUBLIC malluesLib)   
endif()
#preinclude kconfig.h
target_precompile_headers(dashboard PRIVATE  ${kconfig_header_dir_path}/config.h)
target_include_directories(dashboard PRIVATE ${kconfig_header_dir_path})
target_compile_definitions(dashboard PRIVATE CONFIG_REALTEK_APP_DASHBOARD_DEMO_SUPPORT=1)
#include directory for board.h config.h
target_include_directories(dashboard PUBLIC ../)
target_include_directories(dashboard PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(dashboard PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../inc/rtl87x3ep)
target_include_directories(dashboard PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../mdk)
target_include_directories(dashboard PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/bluetooth/leaudio)

#sdk/inc/app
target_include_directories(dashboard PRIVATE ${sdk_app_dir_path})

target_compile_definitions(dashboard PUBLIC RAM_TYPE_DATA_ON=0)

# add lvgl demo
if(CONFIG_REALTEK_APP_USE_LVGL_FOR_DASHBOARD)
target_compile_definitions(dashboard PRIVATE
    CONFIG_SOC_SERIES_RTL8773E
    TARGET_RTL8773E
    LV_KCONFIG_IGNORE
    SUPPORT_ACCESS_SHM=1
    LV_CONF_INCLUDE_SIMPLE
    PRE_UPPERSTACK=1
    LV_LVGL_H_INCLUDE_SIMPLE
)
# LVGL disable thorvg
target_compile_definitions(dashboard PRIVATE LV_CONF_BUILD_DISABLE_THORVG_INTERNAL)
endif()

#boot file
target_sources(dashboard
               PRIVATE ${realtek_start_up_boot_file}
               PRIVATE ${arm_start_up_boot_file})
set_property(SOURCE ${arm_start_up_boot_file} PROPERTY LANGUAGE C)

#generate version.h for app
set(version_path ${CMAKE_CURRENT_SOURCE_DIR}/../version.h)
generate_version("dashboard_app" ${version_path})


#set link script app.ld
generate_ldscript("${CMAKE_CURRENT_SOURCE_DIR}/app.ld" dashboard)

#app link option
set(LINK_FLAGS "-fdata-sections -ffunction-sections -Wl,--gc-sections")
set(EXTRA_LINK_FLAGS "-Wl,-Map=${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/dashboard_${build_bank}.map,--cref,--no-warn-mismatch -specs=nosys.specs")
#app compile option
target_compile_options(dashboard PRIVATE
                    ${mcpu_arch}
                    ${mfpu_arch}
                    ${mfloat_arch}
                    ${march_arch}
                    -mthumb -Wall
                    -Wno-parentheses
                    -Wno-unused-variable
                    -fdata-sections
                    -ffunction-sections
                    -std=gnu99)

target_link_options(dashboard
                    PRIVATE
                    ${mcpu_arch}
		            ${mfpu_arch}
                    ${mfloat_arch}
                    ${march_arch}
                    -mthumb -Wall
                    -Wl,-Map=${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/dashboard_${build_bank}.map
                    -fdata-sections
                    -ffunction-sections
                    -Wl,--gc-sections
                    -Wl,--cref
                    -specs=nosys.specs
                    -Wl,-wrap=malloc
                    -Wl,-wrap=calloc
                    -Wl,-wrap=free
					-Wl,-wrap=realloc
                    -Wl,-wrap=memset_s
                    -Wl,-wrap=memcpy_s)

# post build
set(gcc_tool_path ${REALTEK_SDK_BASE_PATH}/tool/Gadgets/gcc_tool)
set(debug_table_tool_path ${REALTEK_SDK_BASE_PATH}/tool/Gadgets/build_debug_table_tool)

# Platform-specific tool selection
set(gcc_tool_linux_path ${REALTEK_SDK_BASE_PATH}/tool/Gadgets/gcc_tool_linux)
if(BUILD_IN_WINDOW)
    set(HEX2BIN_TOOL ${gcc_tool_path}/Hex2Bin.exe)
    set(PREPEND_HEADER_TOOL ${gcc_tool_path}/prepend_header.exe)
else()
    set(HEX2BIN_TOOL ${gcc_tool_linux_path}/Hex2Bin)
    set(PREPEND_HEADER_TOOL ${gcc_tool_linux_path}/prepend_header)
endif()

add_custom_command(TARGET  dashboard POST_BUILD
            WORKING_DIRECTORY  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
            COMMAND ${CMAKE_OBJCOPY} -O ihex   ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/dashboard_${build_bank}.elf  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/dashboard_${build_bank}.hex
            COMMAND ${HEX2BIN_TOOL}  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/dashboard_${build_bank}.hex ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/dashboard_${build_bank}.bin
            COMMAND ${PREPEND_HEADER_TOOL} /app_code ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/dashboard_${build_bank}.bin   /${encryption_type} ${gcc_tool_path}/../${encryption_key}
            COMMAND ${PREPEND_HEADER_TOOL} /app_code ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/dashboard_${build_bank}.bin   /mp_ini ${CMAKE_CURRENT_SOURCE_DIR}/../mdk/mp.ini
            COMMAND bash ${gcc_tool_path}/md5_generate.sh ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/dashboard_${build_bank}_MP.bin ${CMAKE_CURRENT_SOURCE_DIR}/../version.h
            )

if(BUILD_IN_WINDOW)
    set(BUILD_DEBUG_TABLE_TOOL ${debug_table_tool_path}/build_debug_table.exe)
else()
    set(BUILD_DEBUG_TABLE_TOOL ${gcc_tool_linux_path}/build_debug_table)
endif()

if(NOT ((DEFINED IS_CI_CHECK_FLOW) AND IS_CI_CHECK_FLOW))
	add_custom_command(TARGET  dashboard POST_BUILD
            WORKING_DIRECTORY  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
            COMMAND ${BUILD_DEBUG_TABLE_TOOL} --debug_dir ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path} --su_dir ${CMAKE_CURRENT_SOURCE_DIR}/../../../../build --out_dir ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
            COMMAND ${CMAKE_OBJDUMP} -D -S ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/dashboard_${build_bank}.elf > ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/dashboard_${build_bank}.disasm
            )
	message(STATUS "Debug files are being generated.")
endif()


