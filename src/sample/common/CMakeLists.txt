#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

if((NOT compile_lib_only) AND CONFIG_REALTEK_BT_AUDIO_TRX_APP)
	HEADER_DIRECTORIES(bt_audio_trx_common_src_dir .)
	target_include_directories(btAudioTrx PRIVATE ${bt_audio_trx_common_src_dir})

	if(CONFIG_REALTEK_APP_CFU_TRANSFER_ENABLE)
		target_sources(btAudioTrx  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/app_cfu_transfer.c")
	endif()

	if(CONFIG_REALTEK_APP_COMMON_CFU_ENABLE)
		target_sources(btAudioTrx  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/app_common_cfu.c")
	endif()

	if(CONFIG_REALTEK_APP_DATA_CAPTURE_ENABLE)
		target_sources(btAudioTrx  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/app_data_capture.c")
	endif()

	if(CONFIG_REALTEK_APP_DSP_CONFIG_ENABLE)
		target_sources(btAudioTrx  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/app_dsp_cfg.c")
	endif()

	target_sources(btAudioTrx PRIVATE
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_nrec.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_sidetone.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_ble_client/transmit_gatt_client.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_dsp_cfg.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_util.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_data_transfer.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_ble_service/transmit_service.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_ble_service/ota_service.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_ble_service/rtk_vendor_dis_gatt_svc.c
			 )
endif()


if((NOT compile_lib_only) AND CONFIG_REALTEK_APP_DASHBOARD_DEMO_SUPPORT)
	HEADER_DIRECTORIES(bt_audio_trx_common_src_dir ./)
	target_include_directories(dashboard PRIVATE ${bt_audio_trx_common_src_dir})

	if(CONFIG_REALTEK_APP_CPU_TRANSFER_ENABLE)
		target_sources(dashboard  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/app_cfu_transfer.c")
	endif()

	if(CONFIG_REALTEK_APP_COMMON_CFU_ENABLE)
		target_sources(dashboard  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/app_common_cfu.c")
	endif()

	if(CONFIG_REALTEK_APP_DATA_CAPTURE_ENABLE)
		target_sources(dashboard  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/app_data_capture.c")
	endif()

	if(CONFIG_REALTEK_APP_DSP_CONFIG_ENABLE)
		target_sources(dashboard  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/app_dsp_cfg.c")
	endif()

	target_sources(dashboard PRIVATE
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_nrec.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_sidetone.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_ble_client/transmit_gatt_client.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_dsp_cfg.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_util.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_data_transfer.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_ble_service/transmit_service.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_ble_service/ota_service.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_ble_service/rtk_vendor_dis_gatt_svc.c
			 )
endif()

if((NOT compile_lib_only) AND CONFIG_REALTEK_APP_TRANSCEIVER)
		HEADER_DIRECTORIES(transceiver_common_inlcude_dicts ${CMAKE_CURRENT_SOURCE_DIR})
		target_include_directories(transceiver PRIVATE ${transceiver_common_inlcude_dicts})
		target_sources(transceiver PRIVATE
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_ble_service/transmit_service.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_ble_service/ota_service.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_ble_service/rtk_vendor_dis_gatt_svc.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_util.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_dsp_cfg.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_data_transfer.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_nrec.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_sidetone.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_common_cfu.c
			 ${CMAKE_CURRENT_SOURCE_DIR}/app_cfu_transfer.c
			 )
endif()
