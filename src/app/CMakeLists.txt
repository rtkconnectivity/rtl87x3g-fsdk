#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

if(CONFIG_REALTEK_BLE_AUDIO)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ble_audio_lib)
endif()

if(CONFIG_REALTEK_MALLEUS)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/malleus)
endif()
# The Wearable LCD / touch / key-button drivers pulled in by the GUI demos are
# per-chip. The honeygui and lvgl boards exist for both 8773E and 8773G, so the
# chip directory and the chip-suffixed source names are selected here.
if(CONFIG_SOC_SERIES_RTL87X3G)
	set(WEARABLE_CHIP_DIR 8773G)
	set(WEARABLE_KEY_BUTTON_SRC key_button_8773g.c)
else()
	set(WEARABLE_CHIP_DIR 8773E)
	set(WEARABLE_KEY_BUTTON_SRC key_button_8773e.c)
endif()

if(CONFIG_REALTEK_APP_HONEYGUI_DEMO_SUPPORT)

	target_include_directories(honeygui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/device/lcd/${WEARABLE_CHIP_DIR}
										PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/device/touch/${WEARABLE_CHIP_DIR}
										PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/device/key_button/${WEARABLE_CHIP_DIR}
										PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/driver/io
										)
	target_sources(honeygui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/device/lcd/${WEARABLE_CHIP_DIR}/lcd_sh8601z_410_502_qspi.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/device/key_button/${WEARABLE_CHIP_DIR}/${WEARABLE_KEY_BUTTON_SRC}
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/device/touch/${WEARABLE_CHIP_DIR}/touch_CHSC6417.c
							)
	
	target_include_directories(honeygui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/system/dfs/romfs)
	target_sources(honeygui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/system/dfs/romfs/romfs.c)
			
endif()
if(CONFIG_REALTEK_APP_RVD_DEMO_SUPPORT)
	target_include_directories(rvd PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/system/dfs/romfs)
	target_sources(rvd PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/system/dfs/romfs/romfs.c)
			
endif()
if(CONFIG_REALTEK_APP_LVGL_DEMO_SUPPORT)

	target_include_directories(LVGL PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/device/lcd/${WEARABLE_CHIP_DIR}
										PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/device/touch/${WEARABLE_CHIP_DIR}
										PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/device/key_button/${WEARABLE_CHIP_DIR}
										PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/driver/io
										)
	target_sources(LVGL PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/device/lcd/${WEARABLE_CHIP_DIR}/lcd_sh8601z_410_502_qspi.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/device/key_button/${WEARABLE_CHIP_DIR}/${WEARABLE_KEY_BUTTON_SRC}
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/device/touch/${WEARABLE_CHIP_DIR}/touch_CHSC6417.c
							)
	if(CONFIG_REALTEK_ROMFS)	
		target_include_directories(LVGL PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/system/dfs/romfs)
		target_sources(LVGL PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/system/dfs/romfs/romfs.c)
	endif()					
endif()
if(CONFIG_REALTEK_APP_BLE_BT5_LVGL_DEMO_SUPPORT)
	target_include_directories(bleBT5Peripheral_mijia PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/device/lcd/8773E
										PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/device/touch/8773E
										PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/device/key_button/8773E
										PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/driver/io
										)
	target_sources(bleBT5Peripheral_mijia PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/device/lcd/8773E/lcd_sh8601z_410_502_qspi.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/device/key_button/8773E/key_button_8773e.c
							PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/device/touch/8773E/touch_CHSC6417.c
							)

	target_include_directories(bleBT5Peripheral_mijia PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/system/dfs/romfs)
	target_sources(bleBT5Peripheral_mijia PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Wearable/system/dfs/romfs/romfs.c)				
endif()