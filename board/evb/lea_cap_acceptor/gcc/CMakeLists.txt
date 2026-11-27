#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

message([STATUS] "[APP]leaCAPAcceptor cmake start build")
set(CMAKE_EXECUTABLE_SUFFIX ".elf")
enable_language(ASM)
add_executable(leaCAPAcceptor)
set(build_target_list ${build_target_list} "leaCAPAcceptor" CACHE INTERNAL "build target list")
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path})
file(GLOB OUT_FILES   ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/*MP*.bin)
if(NOT "${OUT_FILES}" STREQUAL "")
file(REMOVE ${OUT_FILES})
endif()
endif()

set_target_properties(leaCAPAcceptor PROPERTIES
                      ARCHIVE_OUTPUT_DIRECTORY ${lib_output_path}
                      LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
                      RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
                      OUTPUT_NAME leaCAPAcceptor_${build_bank})

#remove to sdk/bin
target_link_libraries(leaCAPAcceptor
                      PUBLIC ${lib_gap}
                      PUBLIC ${lib_rom}
                      PUBLIC ${lib_upperstack}
                      PUBLIC sysmLib
                      PUBLIC halLib
                      PUBLIC bleMgrLib
                      PUBLIC bleAudioLib
                      PUBLIC romLib
                      PUBLIC gapLib
                      PUBLIC upperstackLib
                      PUBLIC m
                      )
if(compile_lib)
target_link_libraries(leaCAPAcceptor
                      PUBLIC ${sysmLib_link}
                      PUBLIC ${halLib_link}
                      PUBLIC ${bleMgrLib_link}
                      PUBLIC ${consoleLib_link}
                      PUBLIC ${bleAudioLib_link}
                      PUBLIC libm.a
                      )
endif()
#preinclude kconfig.h
target_precompile_headers(leaCAPAcceptor PRIVATE  ${kconfig_header_dir_path}/config.h)
target_precompile_headers(leaCAPAcceptor PRIVATE  ../board.h)
target_precompile_headers(leaCAPAcceptor PRIVATE  ../../../../src/sample/lea_samples/lea_cap_acceptor/app_lea_cap_acc_flags.h)

#include directory for board.h config.h
target_include_directories(leaCAPAcceptor PUBLIC ../)
target_include_directories(leaCAPAcceptor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(CONFIG_RTL87X3E)
target_include_directories(leaCAPAcceptor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../inc/rtl87x3e)
elseif(CONFIG_RTL87X3EP)
target_include_directories(leaCAPAcceptor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../inc/rtl87x3ep)
elseif(CONFIG_RTL87X3D)
target_include_directories(leaCAPAcceptor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../inc/rtl87x3d)
elseif(CONFIG_RTL87X3G)
target_include_directories(leaCAPAcceptor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../inc/rtl87x3g)
endif()

target_include_directories(leaCAPAcceptor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../mdk)
target_include_directories(leaCAPAcceptor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/bluetooth/leaudio)
target_include_directories(leaCAPAcceptor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../../../../src/framework/sys)

target_include_directories(leaCAPAcceptor PRIVATE ${kconfig_header_dir_path})

#boot file
target_sources(leaCAPAcceptor
               PRIVATE ${realtek_start_up_boot_file}
               PRIVATE ${arm_start_up_boot_file})
set_property(SOURCE ${arm_start_up_boot_file} PROPERTY LANGUAGE C)

#boot file

target_sources(leaCAPAcceptor PRIVATE 
								../../../../src/mcu/io_hal/common/hw_tim.c
								../../../../src/mcu/module/data_uart_cmd/data_uart.c
								../../../../src/mcu/module/data_uart_cmd/user_cmd_parse.c
								../../../../src/ble/gatt_client/bt_ext_ftl.c
								../../../../src/ble/gatt_client/gattc_tbl_storage.c
								../../../../src/sample/lea_samples/lea_cap_acceptor/app_lea_cap_acc_gap.c
								../../../../src/sample/lea_samples/lea_cap_acceptor/app_lea_cap_acc_main.c
								../../../../src/sample/lea_samples/lea_cap_acceptor/app_lea_cap_acc_user_cmd.c
								../../../../src/sample/lea_samples/lea_cap_acceptor/app_lea_cap_acc_adv.c
								../../../../src/sample/lea_samples/lea_cap_acceptor/app_lea_cap_acc_profile.c
								../../../../src/sample/lea_samples/lea_cap_acceptor/app_lea_cap_acc_bap.c
								../../../../src/sample/lea_samples/lea_cap_acceptor/app_lea_cap_acc_link.c
								../../../../src/sample/lea_samples/lea_cap_acceptor/app_lea_cap_acc_vc_mic.c
								../../../../src/sample/lea_samples/lea_cap_acceptor/app_lea_cap_acc_cfg.c
								../../../../src/sample/lea_samples/lea_cap_acceptor/app_lea_cap_acc_csis.c
								../../../../src/sample/lea_samples/lea_cap_acceptor/app_lea_cap_acc_scan.c
								../../../../src/sample/lea_samples/lea_cap_acceptor/app_lea_cap_acc_audio_data.c
								../../../../src/sample/lea_samples/lea_cap_acceptor/app_lea_cap_acc_mcp.c
								../../../../src/sample/lea_samples/lea_cap_acceptor/app_lea_cap_acc_content.c
								../../../../src/sample/lea_samples/lea_cap_acceptor/app_lea_cap_acc_ccp.c
								../../../../src/sample/lea_samples/lea_cap_acceptor/app_lea_cap_acc_ecfc.c
								)
								
if(CONFIG_RTL87X3D)
target_sources(leaCAPAcceptor PRIVATE 
								../../../../src/mcu/io/rtl87x3d/rtl876x_pinmux.c
								../../../../src/mcu/io/rtl87x3d/rtl876x_rcc.c
								../../../../src/mcu/io/rtl87x3d/rtl876x_tim.c
								../../../../src/mcu/io/rtl87x3d/rtl876x_uart.c
								../../../../src/mcu/io/rtl87x3d/rtl876x_gdma.c
								)
								
target_include_directories(leaCAPAcceptor PRIVATE 
								../../../../inc/rtl87x3d/io
								)
endif()					

#sdk/inc/app
target_include_directories(leaCAPAcceptor PRIVATE 
								../../../../src/ble/profile/server
								../../../../src/ble_mgr
								../../../../src/ble/gatt_client
								../../../../src/mcu/module/data_uart_cmd
								../../../../src/sample/lea_samples/lea_cap_acceptor
								)

#generate version.h for app
set(version_path ${CMAKE_CURRENT_SOURCE_DIR}/../version.h)
if(NOT compile_lib)
generate_version("lea_cap_acceptor_app" ${version_path})
endif()

#set link script app.ld
if(CONFIG_RTL87X3E)
generate_ldscript("${CMAKE_CURRENT_SOURCE_DIR}/app_rtl87x3e.ld" leaCAPAcceptor)
elseif(CONFIG_RTL87X3EP)
generate_ldscript("${CMAKE_CURRENT_SOURCE_DIR}/app_rtl87x3ep.ld" leaCAPAcceptor)
elseif(CONFIG_RTL87X3D)
generate_ldscript("${CMAKE_CURRENT_SOURCE_DIR}/app_rtl87x3d.ld" leaCAPAcceptor)
elseif(CONFIG_RTL87X3G)
generate_ldscript("${CMAKE_CURRENT_SOURCE_DIR}/app_rtl87x3g.ld" leaCAPAcceptor)
endif()

#app link option
set(LINK_FLAGS "-fdata-sections -ffunction-sections -Wl,--gc-sections")
set(EXTRA_LINK_FLAGS "-Wl,-Map=${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/leaCAPAcceptor_${build_bank}.map,--cref,--no-warn-mismatch -specs=nosys.specs")
#app compile option
target_compile_options(leaCAPAcceptor PRIVATE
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

target_link_options(leaCAPAcceptor
                    PRIVATE
                    ${mcpu_arch}
                    ${mfpu_arch}
                    ${mfloat_arch}
                    ${march_arch}
                    -mthumb -Wall
                    -Wl,-Map=${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/leaCAPAcceptor_${build_bank}.map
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

add_custom_command(TARGET  leaCAPAcceptor POST_BUILD
            WORKING_DIRECTORY  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
            COMMAND ${CMAKE_OBJCOPY} -O ihex   ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/leaCAPAcceptor_${build_bank}.elf  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/leaCAPAcceptor_${build_bank}.hex
            COMMAND ${HEX2BIN_TOOL}  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/leaCAPAcceptor_${build_bank}.hex ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/leaCAPAcceptor_${build_bank}.bin
            COMMAND ${PREPEND_HEADER_TOOL} /app_code ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/leaCAPAcceptor_${build_bank}.bin   /${encryption_type} ${gcc_tool_path}/../${encryption_key}
            COMMAND ${PREPEND_HEADER_TOOL} /app_code ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/leaCAPAcceptor_${build_bank}.bin   /mp_ini ${CMAKE_CURRENT_SOURCE_DIR}/../mdk/mp.ini
            COMMAND bash ${gcc_tool_path}/md5_generate.sh ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/leaCAPAcceptor_${build_bank}_MP.bin ${version_path}
            )

if(NOT ((DEFINED IS_CI_CHECK_FLOW) AND IS_CI_CHECK_FLOW))
	add_custom_command(TARGET  leaCAPAcceptor POST_BUILD
            WORKING_DIRECTORY  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
            COMMAND ${BUILD_DEBUG_TABLE_TOOL} --debug_dir ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path} --su_dir ${CMAKE_CURRENT_SOURCE_DIR}/../../../../build --out_dir ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
            COMMAND ${CMAKE_OBJDUMP} -D -S ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/leaCAPAcceptor_${build_bank}.elf > ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/leaCAPAcceptor_${build_bank}.disasm
            )
	message(STATUS "Debug files are being generated.")
endif()