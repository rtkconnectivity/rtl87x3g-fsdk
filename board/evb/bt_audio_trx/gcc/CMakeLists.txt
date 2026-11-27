#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

message([STATUS] "[APP]btAudioTrx cmake start build")
set(CMAKE_EXECUTABLE_SUFFIX ".elf")
enable_language(ASM)
add_executable(btAudioTrx)
set(build_target_list ${build_target_list} "btAudioTrx" CACHE INTERNAL "build target list")

# Set GUI library path for bt_audio_trx
if(CONFIG_RTL87X3E)
    set(lib_gui ${REALTEK_SDK_BASE_PATH}/src/sample/bt_audio_trx/panel/gui_lib/RTL8763E/libgui.a)
elseif(CONFIG_RTL87X3EP)
    set(lib_gui ${REALTEK_SDK_BASE_PATH}/src/sample/bt_audio_trx/panel/gui_lib/RTL8773E/libgui.a)
elseif(CONFIG_RTL87X3D)
    set(lib_gui ${REALTEK_SDK_BASE_PATH}/src/sample/bt_audio_trx/panel/gui_lib/RTL8763D/libgui.a)
elseif(CONFIG_RTL87X3G)
    set(lib_gui ${REALTEK_SDK_BASE_PATH}/src/sample/bt_audio_trx/panel/gui_lib/RTL8773G/libgui.a)
endif()
message([STATUS] "[APP]GUI lib path: ${lib_gui}")

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path})
file(GLOB OUT_FILES   ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/*MP*.bin)
if(NOT "${OUT_FILES}" STREQUAL "")
file(REMOVE ${OUT_FILES})
endif()
endif()

set_target_properties(btAudioTrx PROPERTIES
                      ARCHIVE_OUTPUT_DIRECTORY ${lib_output_path}
                      LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
                      RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
                      OUTPUT_NAME btAudioTrx_${build_bank})

target_sources(btAudioTrx PRIVATE ${REALTEK_SDK_BASE_PATH}/src/ble/profile/server/tps.c)

if(compile_lib)
	target_link_libraries(btAudioTrx
					  PUBLIC ${mbedtlsLib_link}
                      PUBLIC ${audioLib_link}
                      PUBLIC ${btmLib_link}
                      PUBLIC ${gfpsLib_link}
                      PUBLIC ${filesystemLib_link}
                      PUBLIC ${sdLib_link}
                      PUBLIC ${bleMgrLib_link}
                      PUBLIC ${sysmLib_link}
                      PUBLIC ${consoleLib_link}
                      PUBLIC ${remoteLib_link}
                      PUBLIC ${bleAudioLib_link}
					  PUBLIC ${halLib_link}
                      PUBLIC libm.a
                      )
	if(CONFIG_RTL87X3E OR CONFIG_RTL87X3D)
		target_link_libraries(btAudioTrx
						PUBLIC ${usbLib_link}
						PUBLIC ${usbHalLib_link}
						PUBLIC ${malluesLib_link})
	endif()

endif()


if(CONFIG_RTL87X3D OR CONFIG_RTL87X3EP)
target_link_libraries(btAudioTrx
  PUBLIC
    -Wl,--start-group
      audioLib btmLib gfpsLib filesystemLib sdLib bleMgrLib sysmLib mbedtlsLib
      consoleLib remoteLib bleAudioLib halLib romLib gapLib upperstackLib
      ${lib_gui} ${lib_gap} ${lib_rom} ${lib_upperstack}
    -Wl,--end-group
    m
)
else()
target_link_libraries(btAudioTrx
  PUBLIC
    -Wl,--start-group
      audioLib btmLib gfpsLib filesystemLib sdLib bleMgrLib sysmLib mbedtlsLib
      consoleLib remoteLib bleAudioLib halLib romLib gapLib upperstackLib
      ${lib_gap} ${lib_rom} ${lib_upperstack}
    -Wl,--end-group
    m
)
endif()


if(CONFIG_RTL87X3E)
	target_link_libraries(btAudioTrx
                      PUBLIC usbLib
                      PUBLIC usbHalLib )
	if(NOT compile_lib )
		target_link_libraries(btAudioTrx
                      PUBLIC malluesLib )
	endif()
elseif (CONFIG_RTL87X3D)
    target_link_libraries(btAudioTrx
                      PUBLIC usbLib
                      PUBLIC usbHalLib )
elseif (CONFIG_RTL87X3G)
    # the usb audio / charging case configurations need the usb driver,
    # the mdk project links usb.lib and usb_hal.lib unconditionally
    target_link_libraries(btAudioTrx
                      PUBLIC usbLib
                      PUBLIC usbHalLib )
endif()




#preinclude kconfig.h
target_precompile_headers(btAudioTrx PRIVATE  ${kconfig_header_dir_path}/config.h)
target_include_directories(btAudioTrx PRIVATE ${kconfig_header_dir_path})

#include directory for board.h config.h
target_include_directories(btAudioTrx PUBLIC ../)
target_include_directories(btAudioTrx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(CONFIG_RTL87X3E)
target_include_directories(btAudioTrx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../inc/rtl87x3e)
target_include_directories(btAudioTrx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/rtl87x3e/platform)
elseif(CONFIG_RTL87X3EP)
target_include_directories(btAudioTrx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../inc/rtl87x3ep)
target_include_directories(btAudioTrx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/bluetooth/profile)
target_include_directories(btAudioTrx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/platform/cmsis)
elseif(CONFIG_RTL87X3D)
target_include_directories(btAudioTrx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../inc/rtl87x3d)
target_include_directories(btAudioTrx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/rtl87x3d/io)
elseif(CONFIG_RTL87X3G)
target_include_directories(btAudioTrx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../inc/rtl87x3g)
target_include_directories(btAudioTrx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/bluetooth/profile)
target_include_directories(btAudioTrx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/platform/cmsis)
endif()

target_include_directories(btAudioTrx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../mdk)
target_include_directories(btAudioTrx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/bluetooth/leaudio)
#sdk/inc/usb, needed when F_APP_USB_AUDIO_SUPPORT is enabled
target_include_directories(btAudioTrx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/usb
                                            ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/usb/class
                                            ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/usb/composite
                                            ${CMAKE_CURRENT_SOURCE_DIR}/../../../../inc/usb/bc12
                                            )

#sdk/inc/app
target_include_directories(btAudioTrx PRIVATE ${sdk_app_dir_path})
target_compile_definitions(btAudioTrx PUBLIC RAM_TYPE_DATA_ON=0)
#boot file
target_sources(btAudioTrx
               PRIVATE ${realtek_start_up_boot_file}
               PRIVATE ${arm_start_up_boot_file})
set_property(SOURCE ${arm_start_up_boot_file} PROPERTY LANGUAGE C)

#generate version.h for app
set(version_path ${CMAKE_CURRENT_SOURCE_DIR}/../version.h)
generate_version("audio_trx_app" ${version_path})


#set link script app.ld
if(CONFIG_RTL87X3E)
generate_ldscript("${CMAKE_CURRENT_SOURCE_DIR}/app_rtl87x3e.ld" btAudioTrx)
elseif(CONFIG_RTL87X3EP)
generate_ldscript("${CMAKE_CURRENT_SOURCE_DIR}/app_rtl87x3ep.ld" btAudioTrx)
elseif(CONFIG_RTL87X3D)
generate_ldscript("${CMAKE_CURRENT_SOURCE_DIR}/app_rtl87x3d.ld" btAudioTrx)
elseif(CONFIG_RTL87X3G)
generate_ldscript("${CMAKE_CURRENT_SOURCE_DIR}/app_rtl87x3g.ld" btAudioTrx)
endif()
#app link option
set(LINK_FLAGS "-fdata-sections -ffunction-sections -Wl,--gc-sections")
set(EXTRA_LINK_FLAGS "-Wl,-Map=${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btAudioTrx_${build_bank}.map,--cref,--no-warn-mismatch -specs=nosys.specs")

#app compile option

target_compile_options(btAudioTrx PRIVATE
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

target_link_options(btAudioTrx
                    PRIVATE
					${mcpu_arch}
					${mfpu_arch}
					${mfloat_arch}
					${march_arch}
                    -mthumb -Wall
                    -Wl,-Map=${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btAudioTrx_${build_bank}.map
                    -fdata-sections
                    -ffunction-sections
                    -Wl,--gc-sections
                    -Wl,--cref
                    -specs=nosys.specs
                    -Wl,-wrap=malloc
                    -Wl,-wrap=calloc
					-Wl,-wrap=realloc
                    -Wl,-wrap=free
                    -Wl,-wrap=memset_s
                    -Wl,-wrap=memcpy_s)

# post build
set(gcc_tool_path ${REALTEK_SDK_BASE_PATH}/tool/Gadgets/gcc_tool)
set(debug_table_tool_path ${REALTEK_SDK_BASE_PATH}/tool/Gadgets/build_debug_table_tool)
add_custom_command(TARGET  btAudioTrx POST_BUILD
            WORKING_DIRECTORY  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
            COMMAND ${CMAKE_OBJCOPY} -O ihex   ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btAudioTrx_${build_bank}.elf  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btAudioTrx_${build_bank}.hex
            COMMAND ${HEX2BIN_TOOL}  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btAudioTrx_${build_bank}.hex ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btAudioTrx_${build_bank}.bin
            COMMAND ${PREPEND_HEADER_TOOL} /app_code ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btAudioTrx_${build_bank}.bin   /${encryption_type} ${gcc_tool_path}/../${encryption_key}
            COMMAND ${PREPEND_HEADER_TOOL} /app_code ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btAudioTrx_${build_bank}.bin   /mp_ini ${CMAKE_CURRENT_SOURCE_DIR}/../mdk/mp.ini
            COMMAND bash ${gcc_tool_path}/md5_generate.sh ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btAudioTrx_${build_bank}_MP.bin ${version_path}
            )
			
if(NOT ((DEFINED IS_CI_CHECK_FLOW) AND IS_CI_CHECK_FLOW))
	add_custom_command(TARGET  btAudioTrx POST_BUILD
            WORKING_DIRECTORY  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
            COMMAND ${BUILD_DEBUG_TABLE_TOOL} --debug_dir ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path} --su_dir ${CMAKE_CURRENT_SOURCE_DIR}/../../../../build --out_dir ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
            COMMAND ${CMAKE_OBJDUMP} -D -S ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btAudioTrx_${build_bank}.elf > ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/btAudioTrx_${build_bank}.disasm
            )
	message(STATUS "Debug files are being generated.")
endif()