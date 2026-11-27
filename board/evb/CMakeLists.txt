#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

# The library projects below need the library sources, which live outside the
# SDK package (only the prebuilt .a is shipped there).
if(NOT IS_CHECK_FLOW AND EXISTS ${REALTEK_SDK_BASE_PATH}/../hal)
	if(CONFIG_REALTEK_AM_AUDIO)
		check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/framework/audio/gcc)
	endif()

	if(CONFIG_REALTEK_BTM)
		check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/framework/btm/gcc)
	endif()

	#ifconfig compile sysm lib
	if(CONFIG_REALTEK_SYSM)
		check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/framework/sysm/gcc)
	endif()

	#ifconfig compile console lib
	if(CONFIG_REALTEK_CONSOLE)
		check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/framework/console/gcc)
	endif()

	#ifconfig compile remote lib
	if(CONFIG_REALTEK_REMOTE)
		check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/framework/remote/gcc)
	endif()

	#ifconfig compile ble mgr lib
	if(CONFIG_REALTEK_BLE_MGR)
		check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ble_mgr_lib/gcc)
	endif()

	#ifconfig compile filesystem lib
	if(CONFIG_REALTEK_FILESYSTEM)
		check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/filesystem_lib/gcc)
	endif()

	#ifconfig compile sd lib
	if(CONFIG_REALTEK_SD)
		check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/sd_lib/gcc)
	endif()

	#ifconfig compile usb lib
	if(CONFIG_REALTEK_USB)
		check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/usb_lib/gcc)
	endif()

	#ifconfig compile usb hal lib
	if(CONFIG_REALTEK_USB_HAL)
		check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/usb_lib/hal)
	endif()

	#ifconfig compile gfps lib
	if(CONFIG_REALTEK_GFPS)
		check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/gfps_lib/gcc)
	endif()

	#ifconfig compile ble audio lib
	if(CONFIG_REALTEK_BLE_AUDIO)
		check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ble_audio_lib/gcc)
		# bleAudioLib compiles btm/audio framework sources (e.g. bt_mgr.c) that include
		# btm_ver.h/audio_ver.h. When btmLib/audioLib are linked as prebuilt libs
		# (CONFIG_REALTEK_BTM/AM_AUDIO off) their version-gen subdirs are skipped, so
		# generate the version headers here to keep the sources buildable on a clean tree.
		if(NOT CONFIG_REALTEK_BTM)
			generate_version("btm" "${REALTEK_SDK_BASE_PATH}/src/framework/btm/btm_ver.h")
		endif()
		if(NOT CONFIG_REALTEK_AM_AUDIO)
			generate_version("audio" "${REALTEK_SDK_BASE_PATH}/src/framework/audio/core/audio_ver.h")
		endif()
	endif()

	if(CONFIG_REALTEK_MALLEUS)
		check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/malleus_lib/gcc)
	endif()

	if(CONFIG_REALTEK_LIB_TEMPLATE_DEMO)
	    check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lib_template_demo/gcc)
	endif()

	#for mcu aac decode library
	if(CONFIG_REALTEK_MCU_AAC)
	    check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/mcu_aac/gcc)
	endif()

endif()

# lwip and mbedtls are shipped as sources and have no prebuilt .a, so they are
# compiled from source in the SDK package as well.
if(NOT IS_CHECK_FLOW)
	if(CONFIG_REALTEK_LWIP)
	    check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lwip_lib/gcc)
	endif()

	if(CONFIG_REALTEK_MBEDTLS)
	    check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/mbedtls_lib/gcc)
	endif()
endif()

#for app config, only one cmakelist document of app should be add into build system
#for bt audio trx app
if((NOT compile_lib_only) AND(CONFIG_REALTEK_BT_AUDIO_TRX_APP))
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bt_audio_trx/gcc)
endif()

#for esl role esl app
if((NOT compile_lib_only) AND(CONFIG_REALTEK_ESL_ROLE_ESL_APP))
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/esl_role_esl/gcc)
endif()

#for esl role ap app
if((NOT compile_lib_only) AND(CONFIG_REALTEK_ESL_ROLE_AP_APP))
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/esl_role_ap/gcc)
endif()

#for io demo app
if((NOT compile_lib_only) AND(CONFIG_REALTEK_IO_DEMO_APP))
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/io_demo/gcc)
endif()

#for dashboard app
if((NOT compile_lib_only) AND(CONFIG_REALTEK_APP_DASHBOARD_DEMO_SUPPORT))
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/dashboard/gcc)
endif()

#for rvd app
if((NOT compile_lib_only) AND(CONFIG_REALTEK_APP_RVD_DEMO_SUPPORT))
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/rvd/gcc)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/rvd/src)
endif()

#for honeygui app
if((NOT compile_lib_only) AND(CONFIG_REALTEK_APP_HONEYGUI_DEMO_SUPPORT))
if(CONFIG_SOC_SERIES_RTL87X3G)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/honeygui_rtl87x3g/gcc)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/honeygui_rtl87x3g/src)
else()
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/honeygui_rtl87x3ep/gcc)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/honeygui_rtl87x3ep/src)
endif()
endif()

#for hmi_app dashboard
if((NOT compile_lib_only) AND(CONFIG_REALTEK_APP_HMI_DASHBOARD_SUPPORT))
    check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/hmi_dashboard/gcc)
endif()

#for lvgl app
if((NOT compile_lib_only) AND(CONFIG_REALTEK_APP_LVGL_DEMO_SUPPORT))
if(CONFIG_SOC_SERIES_RTL87X3G)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lvgl_rtl87x3g/gcc)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lvgl_rtl87x3g/src)
else()
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lvgl/gcc)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lvgl/src)
endif()
endif()

#for bt hid demo app
if((NOT compile_lib_only) AND(CONFIG_REALTEK_BT_HID_DEMO_APP))
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bt_hid_demo/gcc)
endif()

#for bt audio app
if((NOT compile_lib_only) AND(CONFIG_REALTEK_BT_AUDIO_APP))
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bt_audio/gcc)
endif()


#for audio demo app
if((NOT compile_lib_only) AND(CONFIG_REALTEK_APP_AUDIO_DEMO))
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/audio_demo/gcc)
endif()

if((NOT compile_lib_only) AND(CONFIG_REALTEK_APP_LEA_CAP_ACCEPTOR))
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lea_cap_acceptor/gcc)
endif()

if((NOT compile_lib_only) AND(CONFIG_REALTEK_APP_LEA_CAP_COMMANDER))
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lea_cap_commander/gcc)
endif()

if((NOT compile_lib_only) AND(CONFIG_REALTEK_APP_LEA_CAP_INITIATOR))
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lea_cap_initiator/gcc)
endif()

#for bt iap demo app
if(NOT compile_lib_only AND CONFIG_REALTEK_BT_IAP_DEMO_APP)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bt_iap_demo/gcc)
endif()

if(NOT compile_lib_only AND CONFIG_REALTEK_BT_MAP_DEMO_APP)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bt_map_demo/gcc)
endif()

if(NOT compile_lib_only AND CONFIG_REALTEK_BT_PBAP_DEMO_APP)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bt_pbap_demo/gcc)
endif()

if(NOT compile_lib_only AND CONFIG_REALTEK_BT_SPP_DEMO_APP)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bt_spp_demo/gcc)
endif()

#for usb demo app
if((NOT compile_lib_only) AND(CONFIG_REALTEK_USB_AUDIO_APP OR CONFIG_REALTEK_USB_HID_APP))
    check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/usb_demo/gcc)
endif()

#for bt pan demo app
if((NOT compile_lib_only) AND(CONFIG_REALTEK_BT_PAN_DEMO_APP))
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bt_pan_demo/gcc)
endif()

if(NOT compile_lib_only AND CONFIG_REALTEK_APP_OTA_DEMO)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ota_demo/gcc)
endif()

if(NOT compile_lib_only AND CONFIG_REALTEK_APP_BLE_BT5_PERIPHERAL_MIJIA)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/mijia_ble_standard/gcc)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/mijia_ble_standard/miot_spec)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/mijia_ble_standard/json)

#for lvgl app
if(CONFIG_REALTEK_APP_BLE_BT5_LVGL_DEMO_SUPPORT)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/mijia_ble_standard/lvgl_src)
endif()

endif()

if(NOT compile_lib_only AND CONFIG_REALTEK_APP_BLE_BROADCASTER)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ble_broadcaster/gcc)
endif()

if(NOT compile_lib_only AND CONFIG_REALTEK_APP_BLE_BT5_CENTRAL)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ble_bt5_central/gcc)
endif()

if(NOT compile_lib_only AND CONFIG_REALTEK_APP_BLE_BT5_PERIPHERAL)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ble_bt5_peripheral/gcc)
endif()

if(NOT compile_lib_only AND CONFIG_REALTEK_APP_BLE_CENTRAL)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ble_central/gcc)
endif()

if(NOT compile_lib_only AND CONFIG_REALTEK_APP_BLE_OBSERVER)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ble_observer/gcc)
endif()

if(NOT compile_lib_only AND CONFIG_REALTEK_APP_BLE_PERIPHERAL)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ble_peripheral/gcc)
endif()

if(NOT compile_lib_only AND CONFIG_REALTEK_APP_BLE_SCATTERNET)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ble_scatternet/gcc)
endif()


if(NOT compile_lib_only AND CONFIG_REALTEK_APP_TRANSCEIVER)
      check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/transceiver/gcc)
endif()

if(IS_CHECK_FLOW AND CONFIG_REALTEK_LWIP)
      check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/lwip_lib/gcc)
endif()

if(IS_CHECK_FLOW AND CONFIG_REALTEK_MBEDTLS)
      check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/mbedtls_lib/gcc)
endif()

