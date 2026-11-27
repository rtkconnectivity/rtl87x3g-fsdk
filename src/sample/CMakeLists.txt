#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

if(CONFIG_REALTEK_BT_AUDIO_TRX_APP)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/common)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bt_audio_trx)

	#to do: use different macro to add gui 
	if(NOT CONFIG_RTL87X3E)
	#	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/gui)
	endif()
	# if(CONFIG_REALTEK_FLASH_MAP_16M)
	# 	if(NOT compile_lib_only)
	# 		if(NOT CONFIG_RTL87X3D)
	# 			target_sources(btAudioTrx PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/gui/realgui/engine/hw_acc/rtl8773e/acc_rtk_ppe.c )
	# 		endif()
	# 	endif()
	# endif()
	if(CONFIG_REALTEK_APP_BT_AUDIO_TRI_DONGLE)
		check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bt_audio_tri_dongle)
	endif()
endif()

if(CONFIG_REALTEK_ESL_ROLE_ESL_APP)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/esl/esl_role_esl)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/esl/lib)
endif()

if(CONFIG_REALTEK_ESL_ROLE_AP_APP)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/esl/esl_role_ap)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/esl/lib)
endif()

if(CONFIG_REALTEK_IO_DEMO_APP)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/io_demo)
endif()

if(CONFIG_REALTEK_BT_HID_DEMO_APP)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bt_hid_demo)
endif()

if(CONFIG_REALTEK_BT_AUDIO_APP)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bt_audio)
endif()

if(CONFIG_REALTEK_APP_LEA_CAP_ACCEPTOR)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lea_cap_acceptor)
endif()

if(CONFIG_REALTEK_APP_LEA_CAP_COMMANDER)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lea_cap_commander)
endif()

if(CONFIG_REALTEK_APP_LEA_CAP_INITIATOR)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lea_cap_initiator)
endif()

if(CONFIG_REALTEK_BT_IAP_DEMO_APP)
    check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bt_iap_demo)
endif()

if(CONFIG_REALTEK_BT_L2CAP_DEMO_APP)
    check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bt_l2cap_demo)
endif()

if(CONFIG_REALTEK_BT_PAN_DEMO_APP)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bt_pan_demo)
endif()

if(CONFIG_REALTEK_APP_DASHBOARD_DEMO_SUPPORT)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/dashboard)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/common)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bt_audio_trx)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/gui)
	# realgui only adds realgui/ itself to the include path; headers in sub directories
	# (e.g. widget/gui_obj) are included as "xxx.h" from elsewhere, so add them all.
	if(TARGET guiLib)
		file(GLOB_RECURSE _gui_realgui_dirs LIST_DIRECTORIES true
		     ${CMAKE_CURRENT_SOURCE_DIR}/gui/realgui/*)
		foreach(_gui_dir ${_gui_realgui_dirs})
			if(IS_DIRECTORY ${_gui_dir})
				file(GLOB _gui_hdrs ${_gui_dir}/*.h)
				if(_gui_hdrs)
					target_include_directories(guiLib PUBLIC ${_gui_dir})
				endif()
			endif()
		endforeach()
		# 3rd headers are included as "box2d/xxx.h", so realgui and 3rd roots are needed.
		target_include_directories(guiLib PUBLIC
			${CMAKE_CURRENT_SOURCE_DIR}/gui/realgui
			${CMAKE_CURRENT_SOURCE_DIR}/gui/realgui/3rd
			${CMAKE_CURRENT_SOURCE_DIR}/gui/realgui/3rd/box2d/include)
		# realgui only adds sources of sub directories that have a CMakeLists.txt, so
		# directories like widget/ are skipped (gui_obj.c etc.); add what is missing.
		get_target_property(_gui_have_srcs guiLib SOURCES)
		file(GLOB_RECURSE _gui_all_srcs
		     ${CMAKE_CURRENT_SOURCE_DIR}/gui/realgui/*.c
		     ${CMAKE_CURRENT_SOURCE_DIR}/gui/realgui/*.cpp)
		# simulator-only sources (SDL/EGL) must not be built into the MCU target
		list(FILTER _gui_all_srcs EXCLUDE REGEX "/3rd/sim")
		set(_gui_missing_srcs "")
		foreach(_gui_src ${_gui_all_srcs})
			list(FIND _gui_have_srcs ${_gui_src} _gui_idx)
			if(_gui_idx EQUAL -1)
				list(APPEND _gui_missing_srcs ${_gui_src})
			endif()
		endforeach()
		if(_gui_missing_srcs)
			list(LENGTH _gui_missing_srcs _gui_n)
			message(STATUS "[GUI] add ${_gui_n} sources missed by realgui/CMakeLists.txt")
			target_sources(guiLib PRIVATE ${_gui_missing_srcs})
		endif()
	endif()
	# if(NOT compile_lib_only)
	#     target_sources(dashboard PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/gui/realgui/engine/hw_acc/rtl8773e/acc_rtk_ppe.c )
	# endif()
	if(CONFIG_REALTEK_APP_USE_LVGL_FOR_DASHBOARD)
	include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../mcu/display/hardware/ppe/src/device/rtl8773e
						${CMAKE_CURRENT_SOURCE_DIR}/../mcu/display/hardware/ppe/inc/rtl8773e
						${CMAKE_CURRENT_SOURCE_DIR}/../mcu/display/hardware/idu/src/device/rtl8773e
						${CMAKE_CURRENT_SOURCE_DIR}/../mcu/display/hardware/idu/inc)

	include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../../inc/rtl87x3ep/io					
						${CMAKE_CURRENT_SOURCE_DIR}/../../inc/rtl87x3ep/platform
						${CMAKE_CURRENT_SOURCE_DIR}/../../inc/rtl87x3ep/platform/cmsis
						${CMAKE_CURRENT_SOURCE_DIR}/../../inc/platform)

	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lvgl)
endif()
endif()



if(CONFIG_REALTEK_APP_HONEYGUI_DEMO_SUPPORT)
	# check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/gui)
	# if(NOT compile_lib_only)
	#     target_sources(honeygui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/gui/realgui/engine/hw_acc/rtl8773e/acc_rtk_ppe.c )
	# endif()
endif()

if(CONFIG_REALTEK_APP_LVGL_DEMO_SUPPORT)
	# The PPE / IDU device headers are per-chip; the lvgl board has both a 8773E
	# and a 8773G variant, so pick the directory that matches the current SOC.
	include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../mcu/display/hardware/ppe/src/device/${DISPLAY_DEVICE_DIR}
						${CMAKE_CURRENT_SOURCE_DIR}/../mcu/display/hardware/ppe/inc/${DISPLAY_DEVICE_DIR}
						${CMAKE_CURRENT_SOURCE_DIR}/../mcu/display/hardware/idu/src/device/${DISPLAY_DEVICE_DIR}
						${CMAKE_CURRENT_SOURCE_DIR}/../mcu/display/hardware/idu/inc)

	if(CONFIG_SOC_SERIES_RTL87X3G)
		include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../../inc/rtl87x3g/io
							${CMAKE_CURRENT_SOURCE_DIR}/../../inc/rtl87x3g/platform
							${CMAKE_CURRENT_SOURCE_DIR}/../../inc/rtl87x3g/platform/cmsis
							${CMAKE_CURRENT_SOURCE_DIR}/../../inc/platform)
	else()
		include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../../inc/rtl87x3ep/io
							${CMAKE_CURRENT_SOURCE_DIR}/../../inc/rtl87x3ep/platform
							${CMAKE_CURRENT_SOURCE_DIR}/../../inc/rtl87x3ep/platform/cmsis
							${CMAKE_CURRENT_SOURCE_DIR}/../../inc/platform)
	endif()

    check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lvgl)

	# Same level as the Zephyr samples/lvgl reference, so benchmark figures are
	# comparable. Needs an app partition >= 856 KB (see the board's gcc/README);
	# compile.cmake puts -Os in the directory scope, this option overrides it.
	set(LVGL_OPT_LEVEL "-Ofast" CACHE STRING "Optimization level used to build the LVGL targets")
	# -w: LVGL is third-party code that warns heavily; silencing it here keeps the
	# CI warning check meaningful for our own sources instead of globally off.
	foreach(_lvgl_target lvgl lvgl_demos lvgl_examples LVGL)
		if(TARGET ${_lvgl_target})
			target_compile_options(${_lvgl_target} PRIVATE ${LVGL_OPT_LEVEL} -w)
		endif()
	endforeach()
endif()
if(CONFIG_REALTEK_APP_RVD_DEMO_SUPPORT)
	# check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/gui)
endif()
if(CONFIG_REALTEK_APP_AUDIO_DEMO)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/audio_demo)
endif()

if(CONFIG_REALTEK_BT_MAP_DEMO_APP)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bt_map_demo)
endif()

if(CONFIG_REALTEK_BT_PBAP_DEMO_APP)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bt_pbap_demo)
endif()

if(CONFIG_REALTEK_BT_SPP_DEMO_APP)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bt_spp_demo)
endif()

if(CONFIG_REALTEK_LWIP)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lwip)
endif()

if(CONFIG_REALTEK_MBEDTLS)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/mbedtls)
endif()

if(CONFIG_REALTEK_APP_BLE_BROADCASTER)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ble_broadcaster)
endif()

if(CONFIG_REALTEK_APP_BLE_BT5_CENTRAL)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ble_bt5_central)
endif()

if(CONFIG_REALTEK_APP_BLE_BT5_PERIPHERAL)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ble_bt5_peripheral)
endif()

if(CONFIG_REALTEK_APP_BLE_CENTRAL)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ble_central)
endif()

if(CONFIG_REALTEK_APP_BLE_OBSERVER)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ble_observer)
endif()

if(CONFIG_REALTEK_APP_BLE_PERIPHERAL)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ble_peripheral)
endif()

if(CONFIG_REALTEK_APP_BLE_SCATTERNET)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ble_scatternet)
endif()

if(CONFIG_REALTEK_USB_AUDIO_APP OR CONFIG_REALTEK_USB_HID_APP)
    check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/usb_demo)
endif()

if(CONFIG_REALTEK_APP_OTA_DEMO)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ota_demo)
endif()

if(CONFIG_REALTEK_APP_BLE_BT5_PERIPHERAL_MIJIA)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/mijia_ble_standard)
	if(CONFIG_REALTEK_APP_BLE_BT5_LVGL_DEMO_SUPPORT)
		include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../mcu/display/hardware/ppe/src/device/rtl8773e
							${CMAKE_CURRENT_SOURCE_DIR}/../mcu/display/hardware/ppe/inc/rtl8773e
							${CMAKE_CURRENT_SOURCE_DIR}/../mcu/display/hardware/idu/src/device/rtl8773e
							${CMAKE_CURRENT_SOURCE_DIR}/../mcu/display/hardware/idu/inc)

		include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../../inc/rtl87x3ep/io					
							${CMAKE_CURRENT_SOURCE_DIR}/../../inc/rtl87x3ep/platform
							${CMAKE_CURRENT_SOURCE_DIR}/../../inc/rtl87x3ep/platform/cmsis
							${CMAKE_CURRENT_SOURCE_DIR}/../../inc/platform)

		check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lvgl)
	endif()
endif()

if(CONFIG_REALTEK_LIB_TEMPLATE_DEMO)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lib_template_demo)
endif()

if(CONFIG_REALTEK_APP_LEA_CAP_ACCEPTOR)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lea_samples/lea_cap_acceptor)
endif()

if(CONFIG_REALTEK_APP_LEA_CAP_COMMANDER)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lea_samples/lea_cap_commander)
endif()

if(CONFIG_REALTEK_APP_LEA_CAP_INITIATOR)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lea_samples/lea_cap_initiator)
endif()

if(CONFIG_REALTEK_APP_TRANSCEIVER)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/transceiver)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/common)
endif()