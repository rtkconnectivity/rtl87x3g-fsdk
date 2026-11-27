#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

message([STATUS] "[APP]btPanDemo cmake start build")
set(CMAKE_EXECUTABLE_SUFFIX ".elf")
enable_language(ASM)
add_executable(btPanDemo)
set(build_target_list ${build_target_list} "btPanDemo" CACHE INTERNAL "build target list")

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path})
file(GLOB OUT_FILES   ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/*MP*.bin)
if(NOT "${OUT_FILES}" STREQUAL "")
file(REMOVE ${OUT_FILES})
endif()
endif()

set_target_properties(btPanDemo PROPERTIES
                      ARCHIVE_OUTPUT_DIRECTORY ${lib_output_path}
                      LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
                      RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
                      OUTPUT_NAME btPanDemo_${build_bank})
					  
if(compile_lib)
	target_link_libraries(btPanDemo	
                              PUBLIC
					  -Wl,--start-group	
					   ${sysmLib_link}
					   ${consoleLib_link}
					   ${audioLib_link}
					   ${lwipLib_link}
					   ${mbedtlsLib_link}		
					   ${remoteLib_link}
					   ${halLib_link}
					   ${btmLib_link}
					  -Wl,--end-group
                                 libm.a
                      )				  
endif()			

#remove to sdk/bin
target_link_libraries(btPanDemo
                      PUBLIC
		      -Wl,--start-group
                       audioLib                      
                       halLib
                       sysmLib
                       consoleLib
                       remoteLib
		       mbedtlsLib
		      lwipLib
		        btmLib
                       romLib
                       gapLib
                       upperstackLib
		       ${lib_gap}
                       ${lib_rom}
                       ${lib_upperstack}
			-Wl,--end-group
		       m
                      )				  
					  
					  


#io srcs and headers
target_sources(btPanDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io_hal/common/hw_tim.c)
if(CONFIG_RTL87X3D)
target_sources(btPanDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io_hal/common/hal_i2c.c)
target_sources(btPanDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io_hal/common/hal_gpio.c)
target_sources(btPanDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io_hal/common/hal_dma_internal.c)
target_sources(btPanDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io_hal/common/hal_pinmux.c)
target_sources(btPanDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io_hal/rtl87x3d/hal_gpio_int.c)

target_sources(btPanDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io/rtl87x3d/rtl876x_uart.c)
target_sources(btPanDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io/rtl87x3d/rtl876x_gdma.c)
target_sources(btPanDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io/rtl87x3d/rtl876x_rcc.c)
target_sources(btPanDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io/rtl87x3d/rtl876x_tim.c)
target_sources(btPanDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io/rtl87x3d/rtl876x_pinmux.c)
target_sources(btPanDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io/rtl87x3d/rtl876x_i2c.c)
target_sources(btPanDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io/rtl87x3d/rtl876x_gpio.c)
target_include_directories(btPanDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io/rtl87x3d)
target_include_directories(btPanDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io_hal/rtl87x3d)
endif()
target_include_directories(btPanDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/io_hal/common)

#console srcs and headers
target_sources(btPanDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/module/console/transport/console_uart.c)
target_include_directories(btPanDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/mcu/module/console/transport)
target_precompile_headers(btPanDemo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/sample/mbedtls/include/mbedtls/mbedtls_config.h)

#preinclude kconfig.h
target_precompile_headers(btPanDemo PRIVATE  ${kconfig_header_dir_path}/config.h)
target_precompile_headers(btPanDemo PRIVATE  ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/sample/bt_pan_demo/app_flags.h)
target_include_directories(btPanDemo PRIVATE  ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/sample/lwip/src/arch)
target_include_directories(btPanDemo PRIVATE  ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/sample/lwip/src/include)
target_include_directories(btPanDemo PRIVATE  ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/sample/lwip)
target_include_directories(btPanDemo PRIVATE  ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/sample/lwip/src)
target_include_directories(btPanDemo PRIVATE  ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/sample/lwip/src/include/lwip/apps)
target_include_directories(btPanDemo PRIVATE  ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/sample/mbedtls/include)
target_include_directories(btPanDemo PRIVATE  ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/sample/mbedtls/library)
target_include_directories(btPanDemo PRIVATE  ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/sample/mbedtls/tf-psa-crypto/drivers/builtin/include)
target_include_directories(btPanDemo PRIVATE  ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/sample/mbedtls/tf-psa-crypto/include)
target_include_directories(btPanDemo PRIVATE  ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/sample/mbedtls/tf-psa-crypto/core)
target_include_directories(btPanDemo PRIVATE ${kconfig_header_dir_path})

#include directory for board.h config.h
target_include_directories(btPanDemo PUBLIC ../)
target_include_directories(btPanDemo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(CONFIG_RTL87X3E)
target_include_directories(btPanDemo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../inc/rtl87x3e)
elseif(CONFIG_RTL87X3EP)
target_include_directories(btPanDemo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../inc/rtl87x3ep)
elseif(CONFIG_RTL87X3D)
target_include_directories(btPanDemo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../inc/rtl87x3d)
elseif(CONFIG_RTL87X3G)
target_include_directories(btPanDemo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../inc/rtl87x3g)
endif()

target_include_directories(btPanDemo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../mdk)

#sdk/inc/app
target_include_directories(btPanDemo PRIVATE ${sdk_app_dir_path})
target_compile_definitions(btPanDemo PUBLIC RAM_TYPE_DATA_ON=0)
#boot file
target_sources(btPanDemo
               PRIVATE ${realtek_start_up_boot_file}
               PRIVATE ${arm_start_up_boot_file})
set_property(SOURCE ${arm_start_up_boot_file} PROPERTY LANGUAGE C)

#generate version.h for app
set(version_path ${CMAKE_CURRENT_SOURCE_DIR}/../version.h)
generate_version("pan_demo_app" ${version_path})


#set link script app.ld
if(CONFIG_RTL87X3E)
generate_ldscript("${CMAKE_CURRENT_SOURCE_DIR}/app_rtl87x3e.ld" btPanDemo)
elseif(CONFIG_RTL87X3EP)
generate_ldscript("${CMAKE_CURRENT_SOURCE_DIR}/app_rtl87x3ep.ld" btPanDemo)
elseif(CONFIG_RTL87X3D)
generate_ldscript("${CMAKE_CURRENT_SOURCE_DIR}/app_rtl87x3d.ld" btPanDemo)
elseif(CONFIG_RTL87X3G)
generate_ldscript("${CMAKE_CURRENT_SOURCE_DIR}/app_rtl87x3g.ld" btPanDemo)
endif()
#app link option
set(LINK_FLAGS "-fdata-sections -ffunction-sections -Wl,--gc-sections")
set(EXTRA_LINK_FLAGS "-Wl,-Map=${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btPanDemo_${build_bank}.map,--cref,--no-warn-mismatch -specs=nosys.specs")

#app compile option
target_compile_options(btPanDemo PRIVATE
                    ${mcpu_arch}
                    ${mfpu_arch}
                    ${mfloat_arch}
                    ${march_arch}
                    -mthumb -Wall
                    -Wno-parentheses
                    -Wno-unused-variable
                    -fdata-sections
                    -ffunction-sections
                    -std=c11)

target_link_options(btPanDemo
                    PRIVATE
                    ${mcpu_arch}
					${mfpu_arch}
					${mfloat_arch}
					${march_arch}
                    -mthumb -Wall
                    -Wl,-Map=${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btPanDemo_${build_bank}.map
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
add_custom_command(TARGET  btPanDemo POST_BUILD
            WORKING_DIRECTORY  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
            COMMAND ${CMAKE_OBJCOPY} -O ihex   ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btPanDemo_${build_bank}.elf  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btPanDemo_${build_bank}.hex
            COMMAND ${HEX2BIN_TOOL}  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btPanDemo_${build_bank}.hex ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btPanDemo_${build_bank}.bin
            COMMAND ${PREPEND_HEADER_TOOL} /app_code ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btPanDemo_${build_bank}.bin   /${encryption_type} ${gcc_tool_path}/../${encryption_key}
            COMMAND ${PREPEND_HEADER_TOOL} /app_code ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btPanDemo_${build_bank}.bin   /mp_ini ${CMAKE_CURRENT_SOURCE_DIR}/../mdk/mp.ini
            COMMAND bash ${gcc_tool_path}/md5_generate.sh ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btPanDemo_${build_bank}_MP.bin ${version_path}
            )


if(NOT ((DEFINED IS_CI_CHECK_FLOW) AND IS_CI_CHECK_FLOW))
	add_custom_command(TARGET  btPanDemo POST_BUILD
            WORKING_DIRECTORY  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
            COMMAND ${BUILD_DEBUG_TABLE_TOOL} --debug_dir ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path} --su_dir ${CMAKE_CURRENT_SOURCE_DIR}/../../../../build --out_dir ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
            COMMAND ${CMAKE_OBJDUMP} -D -S ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btPanDemo_${build_bank}.elf > ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btPanDemo_${build_bank}.disasm
            )
	message(STATUS "Debug files are being generated.")
endif()