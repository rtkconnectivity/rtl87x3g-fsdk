#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

# DISPLAY_DEVICE_DIR (rtl8773e / rtl8773g) is selected in config/cmake/build.cmake.

if(CONFIG_REALTEK_SD)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/sd_mgr)
endif()

if(CONFIG_REALTEK_FILESYSTEM)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/fatfs)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/local_audio)
endif()

if(CONFIG_REALTEK_USB)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/usb/device)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/usb/common)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/usb/host)
endif()

if(CONFIG_REALTEK_USB_HAL)
	if(CONFIG_RTL87X3G)
		check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/usb/hal/87x3g)
	endif()
	if((CONFIG_RTL87X3E OR CONFIG_RTL87X3D) AND NOT ${IS_CHECK_FLOW})
		check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/usb/hal)
	endif()
endif()

if((NOT compile_lib_only) AND (CONFIG_REALTEK_BT_AUDIO_TRX_APP) )
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/module)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/io_hal)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/io)
endif()

if((NOT compile_lib_only) AND (CONFIG_REALTEK_APP_DASHBOARD_DEMO_SUPPORT) )
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/module)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/io_hal)
endif()

if((NOT compile_lib_only) AND (CONFIG_REALTEK_APP_RVD_DEMO_SUPPORT) )
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/module)
endif()

if((NOT compile_lib_only) AND (CONFIG_REALTEK_APP_TRANSCEIVER) )
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/module)
endif()

if(CONFIG_REALTEK_BT_AUDIO_TRX_APP AND CONFIG_REALTEK_FLASH_MAP_16M AND (NOT CONFIG_RTL87X3D) AND (NOT CONFIG_RTL87X3E))
	if(NOT compile_lib_only)
		target_sources(btAudioTrx PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/bindings/honeygui/hardware_engine/PPE/rtl8773e/acc_ppe.c)
	endif()
	target_sources(btAudioTrx PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/ppe/src/device/rtl8773e/rtl_ppe.c
								PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc.c
								PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc_dbic.c
								PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc_dbib.c
								PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/src/device/rtl_common/rtl_idu.c
								PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/src/device/rtl8773e/rtl_idu_int.c
								PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc_edpi.c)
	target_include_directories(btAudioTrx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/ppe/src/device/rtl8773e
										  PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/ppe/inc/rtl8773e
										  PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/inc
										  PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl8773e
										  PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/inc
										  PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/src/device/rtl8773e)
#	set(LIBRARY_NAME btAudioTrx)
#	set(ZEPHYR_BASE OFF)
#	set(CONFIG_REALTEK_DISPLAY ON)
#check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/display)
elseif(CONFIG_REALTEK_APP_DASHBOARD_DEMO_SUPPORT)
	target_sources(dashboard PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/ppe/src/device/rtl8773e/rtl_ppe.c
								PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc.c
								PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc_dbic.c
								PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc_dbib.c
								PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/src/device/rtl_common/rtl_idu.c
								PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/src/device/rtl8773e/rtl_idu_int.c
								PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc_edpi.c)
	if(NOT compile_lib_only)
		target_sources(dashboard PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/bindings/honeygui/hardware_engine/PPE/rtl8773e/acc_ppe.c )
	endif()
	target_include_directories(dashboard PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/ppe/src/device/rtl8773e
											PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/ppe/inc/rtl8773e
											PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/inc
											PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl8773e
											PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/inc
											PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/src/device/rtl8773e)
elseif(CONFIG_REALTEK_APP_RVD_DEMO_SUPPORT)
	target_sources(rvd PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/ppe/src/device/rtl8773e/rtl_ppe.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc_dbic.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc_dbib.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/src/device/rtl_common/rtl_idu.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/src/device/rtl8773e/rtl_idu_int.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc_edpi.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/io_hal/common/hal_gpio.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/io_hal/rtl87x3ep/hal_gpio_int.c)
	if(NOT compile_lib_only)
		target_sources(rvd PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/bindings/honeygui/hardware_engine/PPE/rtl8773e/acc_ppe.c )
	endif()
	target_include_directories(rvd PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/ppe/src/device/rtl8773e
										PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/ppe/inc/rtl8773e
										PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/inc
										PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl8773e
										PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/inc
										PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/src/device/rtl8773e
										PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware
										)
elseif(CONFIG_REALTEK_APP_HONEYGUI_DEMO_SUPPORT)
	target_sources(honeygui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/ppe/src/device/${DISPLAY_DEVICE_DIR}/rtl_ppe.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc_dbic.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc_dbib.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/src/device/rtl_common/rtl_idu.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/src/device/${DISPLAY_DEVICE_DIR}/rtl_idu_int.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc_edpi.c)
	if(NOT compile_lib_only)
		target_sources(honeygui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/bindings/honeygui/hardware_engine/PPE/${DISPLAY_DEVICE_DIR}/acc_ppe.c )
	endif()
	target_include_directories(honeygui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/ppe/src/device/${DISPLAY_DEVICE_DIR}
										PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/ppe/inc/${DISPLAY_DEVICE_DIR}
										PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/inc
										PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/${DISPLAY_DEVICE_DIR}
										PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/inc
										PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/src/device/${DISPLAY_DEVICE_DIR})
elseif(CONFIG_REALTEK_APP_LVGL_DEMO_SUPPORT)
	target_sources(LVGL PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/ppe/src/device/${DISPLAY_DEVICE_DIR}/rtl_ppe.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc_dbic.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc_dbib.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/src/device/rtl_common/rtl_idu.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/src/device/${DISPLAY_DEVICE_DIR}/rtl_idu_int.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc_edpi.c)

	target_include_directories(LVGL PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/ppe/src/device/${DISPLAY_DEVICE_DIR}
										PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/ppe/inc/${DISPLAY_DEVICE_DIR}
										PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/inc
										PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/${DISPLAY_DEVICE_DIR}
										PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/inc
										PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/src/device/${DISPLAY_DEVICE_DIR})
elseif(CONFIG_REALTEK_APP_BLE_BT5_LVGL_DEMO_SUPPORT)
	target_sources(bleBT5Peripheral_mijia PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/ppe/src/device/rtl8773e/rtl_ppe.c
						PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc.c
						PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc_dbic.c
						PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc_dbib.c
						PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/src/device/rtl_common/rtl_idu.c
						PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/src/device/rtl8773e/rtl_idu_int.c
						PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl_common/rtl_lcdc_edpi.c)
	target_include_directories(bleBT5Peripheral_mijia PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/ppe/src/device/rtl8773e
									PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/ppe/inc/rtl8773e
									PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/inc
									PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/lcdc/src/device/rtl8773e
									PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/inc
									PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/display/hardware/idu/src/device/rtl8773e)
endif()
