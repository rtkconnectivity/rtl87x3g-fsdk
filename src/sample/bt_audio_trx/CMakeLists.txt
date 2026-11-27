#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

file(GLOB_RECURSE  bt_audio_trx_app_srcs  ./app/*.c)
file(GLOB_RECURSE  bt_audio_trx_app_customer_srcs  ./app_customer/*.c)


file(GLOB_RECURSE  bt_audio_trx_app_customer_remove_srcs  ./app_customer/app_customer_ble.c	)
list(REMOVE_ITEM bt_audio_trx_app_customer_srcs ${bt_audio_trx_app_customer_remove_srcs})

file(GLOB_RECURSE  bt_audio_trx_ble_srcs  ./ble/*.c)
file(GLOB_RECURSE  bt_audio_trx_ble_remove_srcs  ./ble/app_ble_bwps.c)
list(REMOVE_ITEM   bt_audio_trx_ble_srcs ${bt_audio_trx_ble_remove_srcs})

file(GLOB_RECURSE  bt_audio_trx_bond_srcs  ./bond/*.c)
file(GLOB_RECURSE  bt_audio_trx_bqb_srcs  ./bqb/*.c)
file(GLOB_RECURSE  bt_audio_trx_bredr_srcs  ./bredr/*.c)
file(GLOB_RECURSE  bt_audio_trx_bt_aduio_srcs  ./bt_audio/*.c)
file(GLOB_RECURSE  bt_audio_trx_bt_common_srcs  ./bt_common/*.c)
file(GLOB_RECURSE  bt_audio_trx_cmd_srcs  ./cmd/*.c)

file(GLOB_RECURSE  bt_audio_trx_findmy_srcs  ../common/findmy/*.c)
file(GLOB_RECURSE  bt_audio_trx_findmy_remove_srcs  ../common/findmy/fmna/UARP/*.c
                                                    ../common/findmy/ble_profile/firmware_update_service.c)
list(REMOVE_ITEM   bt_audio_trx_findmy_srcs ${bt_audio_trx_findmy_remove_srcs})

file(GLOB_RECURSE  bt_audio_trx_gfps_srcs  ../common/gfps/*.c ./app_gfps/*.c)
file(GLOB_RECURSE  bt_audio_trx_io_srcs  ./io/*.c)
#file(GLOB_RECURSE  bt_audio_trx_ipc_srcs  ./ipc/*.c)
file(GLOB_RECURSE  bt_audio_trx_lea_snk_srcs  ./lea_snk/*.c)
file(GLOB_RECURSE  bt_audio_trx_lea_src_srcs  ./lea_src/*.c)
file(GLOB_RECURSE  bt_audio_trx_module_srcs  ./module/*.c)
file(GLOB_RECURSE  bt_audio_trx_mp_srcs  ./mp/*.c)
file(GLOB_RECURSE  bt_audio_trx_music_playback_srcs  ./music_playback/*.c)
file(GLOB_RECURSE  bt_audio_trx_ota_srcs  ./ota/*.c)
file(GLOB_RECURSE  bt_audio_trx_power_srcs  ./power/*.c)
file(GLOB_RECURSE  bt_audio_trx_smart_pa_srcs  ./smart_pa/*.c)
file(GLOB_RECURSE  bt_audio_trx_source_play_srcs  ./source_play/*.c)
file(GLOB_RECURSE  bt_audio_trx_test_srcs  ./test/*.c)

file(GLOB_RECURSE  bt_audio_trx_transfer_path_srcs  ./transfer_path/*.c)
file(GLOB_RECURSE  bt_audio_trx_transfer_path_remove_srcs  ./app_spi_msg.c)
list(REMOVE_ITEM   bt_audio_trx_transfer_path_srcs ${bt_audio_trx_transfer_path_remove_srcs})

file(GLOB_RECURSE  bt_audio_trx_uart_srcs  ./uart/*.c)
file(GLOB_RECURSE  bt_audio_trx_uart_dfu_srcs  ./uart_dfu/*.c)
file(GLOB_RECURSE  bt_audio_trx_usb_srcs  ./usb/*.c)

file(GLOB_RECURSE  bt_audio_trx_ai_record_srcs  ./ai_record/*.c)

# Add GUI library include path
set(path_gui_include ${CMAKE_CURRENT_SOURCE_DIR}/panel/gui_lib/include)
if(EXISTS ${path_gui_include})
    message([STATUS] "[GUI]GUI include path: ${path_gui_include}")
endif()

if((NOT compile_lib_only) AND CONFIG_REALTEK_BT_AUDIO_TRX_APP)
	HEADER_DIRECTORIES(bt_audio_trx_private_include_dir ${CMAKE_CURRENT_SOURCE_DIR})
	target_include_directories(btAudioTrx PUBLIC ${bt_audio_trx_private_include_dir})
	list(REMOVE_ITEM bt_audio_trx_private_include_dir ${CMAKE_CURRENT_SOURCE_DIR}/console)

    #app preinclude
	target_precompile_headers(btAudioTrx PUBLIC
	          ${CMAKE_CURRENT_SOURCE_DIR}/app/app_flags.h
			  ${CMAKE_CURRENT_SOURCE_DIR}/app/app_flags_customer.h
			  ${CMAKE_CURRENT_SOURCE_DIR}/app/app_lea_flags.h
			  ${CMAKE_CURRENT_SOURCE_DIR}/../../../inc/bluetooth/leaudio/ble_audio_flags.h
			  )
			  
    if(CONFIG_RTL87X3E)
		file(GLOB_RECURSE  bt_audio_trx_usb_srcs  ./usb/*.c)
		file(GLOB_RECURSE  bt_audio_trx_malleus_srcs  ./malleus/*.c)
		target_sources(btAudioTrx
					PRIVATE ${bt_audio_trx_usb_srcs}
					PRIVATE ${bt_audio_trx_malleus_srcs})
	endif()
	
	if(CONFIG_RTL87X3D)
		target_sources(btAudioTrx PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/ipc/ipc.c)
		target_include_directories(btAudioTrx PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/ipc)
        target_sources(btAudioTrx PRIVATE ${bt_audio_trx_usb_srcs})
	endif()

	if(CONFIG_RTL87X3G)
		# same usb sources as the mdk project, needed by the usb audio configs
		target_sources(btAudioTrx PRIVATE ${bt_audio_trx_usb_srcs})
	endif()
	target_sources(btAudioTrx PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}../../../mcu/usb/instance/usb_ms_disk.c)
	target_sources(btAudioTrx 
				PRIVATE ${bt_audio_trx_ai_record_srcs}
				PRIVATE ${bt_audio_trx_app_srcs}
				PRIVATE ${bt_audio_trx_app_customer_srcs}
				PRIVATE ${bt_audio_trx_ble_srcs}
				PRIVATE ${bt_audio_trx_bond_srcs}
				PRIVATE ${bt_audio_trx_bqb_srcs}
				PRIVATE ${bt_audio_trx_bredr_srcs}
				PRIVATE ${bt_audio_trx_bt_aduio_srcs}
				PRIVATE ${bt_audio_trx_bt_common_srcs}
				PRIVATE ${bt_audio_trx_cmd_srcs}
				PRIVATE ${bt_audio_trx_findmy_srcs}
				PRIVATE ${bt_audio_trx_gfps_srcs}
				PRIVATE ${bt_audio_trx_io_srcs}
				PRIVATE ${bt_audio_trx_ipc_srcs}
				PRIVATE ${bt_audio_trx_lea_snk_srcs}
				PRIVATE ${bt_audio_trx_lea_src_srcs}
				PRIVATE ${bt_audio_trx_module_srcs}
				PRIVATE ${bt_audio_trx_mp_srcs}
				PRIVATE ${bt_audio_trx_music_playback_srcs}
				PRIVATE ${bt_audio_trx_ota_srcs}
				PRIVATE ${bt_audio_trx_power_srcs}
				PRIVATE ${bt_audio_trx_smart_pa_srcs}
				PRIVATE ${bt_audio_trx_source_play_srcs}
				PRIVATE ${bt_audio_trx_test_srcs}
				PRIVATE ${bt_audio_trx_transfer_path_srcs}
				PRIVATE ${bt_audio_trx_uart_srcs}
				PRIVATE ${bt_audio_trx_uart_dfu_srcs})
#				PRIVATE ${bt_audio_trx_usb_srcs})
				
	#gui target source
	if(CONFIG_REALTEK_FLASH_MAP_16M  AND (NOT CONFIG_RTL87X3E))
		target_precompile_headers(btAudioTrx PUBLIC ./panel/app_gui_port/gui_port_flags.h)
		file(GLOB_RECURSE  bt_audio_trx_panel_srcs  ./panel/*.c)
		if(NOT compile_lib_only)
			target_sources(btAudioTrx PRIVATE ${bt_audio_trx_panel_srcs})
		endif()
		

	endif()
endif()


# if((NOT compile_lib_only) AND CONFIG_REALTEK_APP_DASHBOARD_DEMO_SUPPORT)

	# HEADER_DIRECTORIES(bt_audio_trx_private_include_dir ${CMAKE_CURRENT_SOURCE_DIR})

	# set(DIR_TO_REMOVE "${CMAKE_CURRENT_SOURCE_DIR}/panel/gui_lib/include")
    # list(REMOVE_ITEM bt_audio_trx_private_include_dir ${DIR_TO_REMOVE})
    # target_include_directories(dashboard PUBLIC ${bt_audio_trx_private_include_dir})

    # #app preinclude
	# target_precompile_headers(dashboard PUBLIC 
	          # ${CMAKE_CURRENT_SOURCE_DIR}/app/app_flags.h
			  # ${CMAKE_CURRENT_SOURCE_DIR}/app/app_flags_customer.h
			  # ${CMAKE_CURRENT_SOURCE_DIR}/app/app_lea_flags.h
			  # ${CMAKE_CURRENT_SOURCE_DIR}/../../../inc/bluetooth/leaudio/ble_audio_flags.h
			  # )

	# target_sources(dashboard 
				# PRIVATE ${bt_audio_trx_app_srcs}
				# PRIVATE ${bt_audio_trx_app_customer_srcs}
				# PRIVATE ${bt_audio_trx_ble_srcs}
				# PRIVATE ${bt_audio_trx_bond_srcs}
				# PRIVATE ${bt_audio_trx_bqb_srcs}
				# PRIVATE ${bt_audio_trx_bredr_srcs}
				# PRIVATE ${bt_audio_trx_bt_aduio_srcs}
				# PRIVATE ${bt_audio_trx_bt_common_srcs}
				# PRIVATE ${bt_audio_trx_cmd_srcs}
				# PRIVATE ${bt_audio_trx_findmy_srcs}
				# PRIVATE ${bt_audio_trx_gfps_srcs}
				# PRIVATE ${bt_audio_trx_io_srcs}
				# PRIVATE ${bt_audio_trx_ipc_srcs}
				# PRIVATE ${bt_audio_trx_lea_snk_srcs}
				# PRIVATE ${bt_audio_trx_lea_src_srcs}
				# PRIVATE ${bt_audio_trx_module_srcs}
				# PRIVATE ${bt_audio_trx_mp_srcs}
				# PRIVATE ${bt_audio_trx_music_playback_srcs}
				# PRIVATE ${bt_audio_trx_ota_srcs}
				# PRIVATE ${bt_audio_trx_power_srcs}
				# PRIVATE ${bt_audio_trx_smart_pa_srcs}
				# PRIVATE ${bt_audio_trx_source_play_srcs}
				# PRIVATE ${bt_audio_trx_test_srcs}
				# PRIVATE ${bt_audio_trx_transfer_path_srcs}
				# PRIVATE ${bt_audio_trx_uart_srcs}
				# PRIVATE ${bt_audio_trx_uart_dfu_srcs}
				# PRIVATE ${bt_audio_trx_usb_srcs})

# endif()
