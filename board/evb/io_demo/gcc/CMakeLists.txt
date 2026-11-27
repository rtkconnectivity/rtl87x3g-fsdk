#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

message([STATUS] "[APP]ioDemo cmake start build")
set(CMAKE_EXECUTABLE_SUFFIX ".elf")
enable_language(ASM)
add_executable(ioDemo)
set(build_target_list ${build_target_list} "ioDemo" CACHE INTERNAL "build target list")

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path})
file(GLOB OUT_FILES   ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/*MP*.bin)
if(NOT "${OUT_FILES}" STREQUAL "")
file(REMOVE ${OUT_FILES})
endif()
endif()

set_target_properties(ioDemo PROPERTIES
                      ARCHIVE_OUTPUT_DIRECTORY ${lib_output_path}
                      LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
                      RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
                      OUTPUT_NAME ioDemo_${build_bank})
target_compile_definitions(ioDemo PRIVATE NOT_SUPPORT_UPPERSTACK )
#remove to sdk/bin
target_link_libraries(ioDemo
                      PUBLIC ${lib_rom}
                      PUBLIC halLib
                      PUBLIC sdLib
                      PUBLIC romLib
                      PUBLIC m
                      )
if(compile_lib)
target_link_libraries(ioDemo                   
                      PUBLIC ${halLib_link}
                      PUBLIC ${sdLib_link}
                      PUBLIC libm.a
                      )
endif()

#preinclude kconfig.h
target_precompile_headers(ioDemo PRIVATE  ${kconfig_header_dir_path}/config.h)
target_include_directories(ioDemo PRIVATE ${kconfig_header_dir_path})

#include directory for board.h config.h
target_include_directories(ioDemo PUBLIC ../)
target_include_directories(ioDemo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
if(CONFIG_RTL87X3E)
target_include_directories(ioDemo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../inc/rtl87x3e)
elseif(CONFIG_RTL87X3EP)
target_include_directories(ioDemo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../inc/rtl87x3ep)
elseif(CONFIG_RTL87X3D)
target_include_directories(ioDemo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../inc/rtl87x3d)
elseif(CONFIG_RTL87X3G)
target_include_directories(ioDemo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../inc/rtl87x3g)
endif()

#io srcs and headers
target_sources(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io_hal/common/hal_dma_internal.c)
target_sources(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io_hal/common/hal_i2c.c)
target_sources(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io_hal/common/hal_gpio.c)
if(CONFIG_RTL87X3E)
target_sources(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io/rtl87x3e/rtl876x_keyscan.c)
target_sources(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io_hal/rtl87x3e/hal_gpio_int.c)
elseif(CONFIG_RTL87X3EP)
target_sources(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io_hal/rtl87x3ep/hal_gpio_int.c)
target_sources(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/module/sw_keyscan/sw_keyscan.c)
elseif(CONFIG_RTL87X3D)
target_sources(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io_hal/rtl87x3d/hal_gpio_int.c)
elseif(CONFIG_RTL87X3G)
target_sources(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io_hal/rtl87x3g/hal_gpio_int.c)
endif()
target_sources(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io_hal/common/hw_tim.c)
target_sources(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io_hal/common/hal_pinmux.c)
target_sources(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io_hal/common/pwm.c)
target_sources(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/module/rtc_calendar/rtc_calendar.c)
target_sources(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/module/ir_detect_pulse/ir_detect_pulse.c)

if(CONFIG_RTL87X3D)
file(GLOB_RECURSE  io_demo_driver_src  ./../../../../src/mcu/io/rtl87x3d/*.c)

target_sources(ioDemo
               PRIVATE ${io_demo_driver_src})
endif()

if(CONFIG_RTL87X3E)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/rtl87x3e/platform)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/rtl87x3e/platform/cmsis)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/rtl87x3e/io)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/rtl87x3e/hal)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../bin/rtl87x3e/upperstack_stamp)
elseif(CONFIG_RTL87X3EP)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/rtl87x3ep/platform)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/rtl87x3ep/platform/cmsis)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/rtl87x3ep/io)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/rtl87x3ep/hal)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../bin/rtl87x3ep/upperstack_stamp)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/module/sw_keyscan)
elseif(CONFIG_RTL87X3D)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/rtl87x3d/platform)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/rtl87x3d/platform/cmsis)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/rtl87x3d/io)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/rtl87x3d/hal)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../bin/rtl87x3d/upperstack_stamp)
elseif(CONFIG_RTL87X3G)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/rtl87x3g/platform)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/rtl87x3g/platform/cmsis)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/rtl87x3g/io)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/rtl87x3g/hal)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../bin/rtl87x3g/upperstack_stamp)
endif()
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/hal/power)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/platform)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/hal/io)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/hal/platform)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/os)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/module/rtc_calendar)
target_include_directories(ioDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/module/ir_detect_pulse)

#sdk/inc/app
target_include_directories(ioDemo PRIVATE ${sdk_app_dir_path})

#boot file
target_sources(ioDemo
               PRIVATE ${realtek_start_up_boot_file}
               PRIVATE ${arm_start_up_boot_file})
set_property(SOURCE ${arm_start_up_boot_file} PROPERTY LANGUAGE C)

#generate version.h for app
set(version_path ${CMAKE_CURRENT_SOURCE_DIR}/../version.h)
generate_version("io_demo_app" ${version_path})


#set link script app.ld
if(CONFIG_RTL87X3E)
generate_ldscript("${CMAKE_CURRENT_SOURCE_DIR}/app_rtl87x3e.ld" ioDemo)
elseif(CONFIG_RTL87X3EP)
generate_ldscript("${CMAKE_CURRENT_SOURCE_DIR}/app_rtl87x3ep.ld" ioDemo)
elseif(CONFIG_RTL87X3D)
generate_ldscript("${CMAKE_CURRENT_SOURCE_DIR}/app_rtl87x3d.ld" ioDemo)
elseif(CONFIG_RTL87X3G)
generate_ldscript("${CMAKE_CURRENT_SOURCE_DIR}/app_rtl87x3g.ld" ioDemo)
endif()

#app link option
set(LINK_FLAGS "-fdata-sections -ffunction-sections -Wl,--gc-sections")
set(EXTRA_LINK_FLAGS "-Wl,-Map=${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/ioDemo_${build_bank}.map,--cref,--no-warn-mismatch -specs=nosys.specs")
#app compile option
target_compile_options(ioDemo PRIVATE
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

target_link_options(ioDemo
                    PRIVATE
                    ${mcpu_arch}
                    ${mfpu_arch}
                    ${mfloat_arch}
                    ${march_arch}
                    -mthumb -Wall
                    -Wl,-Map=${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/ioDemo_${build_bank}.map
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

add_custom_command(TARGET  ioDemo POST_BUILD
            WORKING_DIRECTORY  ${CMAKE_CURRENT_LIST_DIR}/bin/${bin_output_path}
            COMMAND ${CMAKE_OBJCOPY} -O ihex   ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/ioDemo_${build_bank}.elf  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/ioDemo_${build_bank}.hex
            COMMAND ${HEX2BIN_TOOL}  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/ioDemo_${build_bank}.hex ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/ioDemo_${build_bank}.bin
            COMMAND ${PREPEND_HEADER_TOOL} /app_code ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/ioDemo_${build_bank}.bin   /${encryption_type} ${gcc_tool_path}/../${encryption_key}
            COMMAND ${PREPEND_HEADER_TOOL} /app_code ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/ioDemo_${build_bank}.bin   /mp_ini ${CMAKE_CURRENT_SOURCE_DIR}/../mdk/mp.ini
            COMMAND bash ${gcc_tool_path}/md5_generate.sh ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/ioDemo_${build_bank}_MP.bin ${version_path}
            )

if(NOT ((DEFINED IS_CI_CHECK_FLOW) AND IS_CI_CHECK_FLOW))
	add_custom_command(TARGET  ioDemo POST_BUILD
            WORKING_DIRECTORY  ${CMAKE_CURRENT_LIST_DIR}/bin/${bin_output_path}
            COMMAND ${BUILD_DEBUG_TABLE_TOOL} --debug_dir ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path} --su_dir ${CMAKE_CURRENT_SOURCE_DIR}/../../../../build --out_dir ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
            COMMAND ${CMAKE_OBJDUMP} -D -S ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/ioDemo_${build_bank}.elf > ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/ioDemo_${build_bank}.disasm
            )
	message(STATUS "Debug files are being generated.")
endif()