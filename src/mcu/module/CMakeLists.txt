#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#
set(app_module_lcd_module_src "${CMAKE_CURRENT_SOURCE_DIR}/lcd_module/module_lcd_lcdc_qspi.c"
                        		"${CMAKE_CURRENT_SOURCE_DIR}/lcd_module/module_psram.c"
                        		"${CMAKE_CURRENT_SOURCE_DIR}/lcd_module/module_touch_cst816t.c"
                        		"${CMAKE_CURRENT_SOURCE_DIR}/lcd_module/module_lcd_te.c"
								"${CMAKE_CURRENT_SOURCE_DIR}/lcd_module/module_touch_chsc6417.c"
								"${CMAKE_CURRENT_SOURCE_DIR}/lcd_module/module_touch_cst816d.c"
								"${CMAKE_CURRENT_SOURCE_DIR}/lcd_module/module_touch_cst816t.c"
								"${CMAKE_CURRENT_SOURCE_DIR}/lcd_module/module_touch_gt9147.c"
								"${CMAKE_CURRENT_SOURCE_DIR}/lcd_module/module_touch_chsc5816.c")
								

									  
set(app_module_stream_src "${CMAKE_CURRENT_SOURCE_DIR}/stream/spp_stream.c"
						"${CMAKE_CURRENT_SOURCE_DIR}/stream/iap_stream.c"
						"${CMAKE_CURRENT_SOURCE_DIR}/stream/common_stream.c"
						"${CMAKE_CURRENT_SOURCE_DIR}/stream/ble_stream.c")
						
set(app_module_vector_src "${CMAKE_CURRENT_SOURCE_DIR}/vector/vector.c")	
set(app_module_data_transfer_src "${CMAKE_CURRENT_SOURCE_DIR}/data_transfer/data_transfer.c")	

if((NOT compile_lib_only) AND CONFIG_REALTEK_BT_AUDIO_TRX_APP)	
	target_include_directories(btAudioTrx PRIVATE 
					${CMAKE_CURRENT_SOURCE_DIR}/led
					${CMAKE_CURRENT_SOURCE_DIR}/console
					${CMAKE_CURRENT_SOURCE_DIR}/vector
					${CMAKE_CURRENT_SOURCE_DIR}/data_transfer
					${CMAKE_CURRENT_SOURCE_DIR}/stream
					)
					
	set(app_module_lcd_driver_src "${CMAKE_CURRENT_SOURCE_DIR}/lcdc_driver/lcd_sh8601z_454_qspi.c" 
									  "${CMAKE_CURRENT_SOURCE_DIR}/lcdc_driver/lcd_st7801_368_448_qspi.c"
									  "${CMAKE_CURRENT_SOURCE_DIR}/lcdc_driver/lcd_interface.c")
				

	if(CONFIG_RTL87X3E)
		target_sources(btAudioTrx  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/malleus/malleus.c")
		target_include_directories(btAudioTrx PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/malleus)
	endif()
	
	if(CONFIG_RTL87X3D)
		list(REMOVE_ITEM app_module_lcd_module_src "${CMAKE_CURRENT_SOURCE_DIR}/lcd_module/module_psram.c")
		target_include_directories(btAudioTrx PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/buck)
		target_sources(btAudioTrx  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/buck/app_buck_tps62860.c")
		target_sources(btAudioTrx  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/buck/app_buck_apw7564.c")
	endif()
	
	if(CONFIG_REALTEK_FLASH_MAP_16M AND (NOT CONFIG_RTL87X3E) )
		target_include_directories(btAudioTrx PRIVATE 
		${CMAKE_CURRENT_SOURCE_DIR}/lcd_module
		${CMAKE_CURRENT_SOURCE_DIR}/lcdc_driver)
		target_sources(btAudioTrx  PRIVATE ${app_module_lcd_module_src})
		target_sources(btAudioTrx  PRIVATE ${app_module_lcd_driver_src})
	elseif(CONFIG_RTL87X3G)
		# RTL87X3G forces F_APP_PSRAM_ENABLE on for every flash map, so the
		# psram module is needed even though its GUI is not built.
		target_include_directories(btAudioTrx PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/lcd_module)
		target_sources(btAudioTrx  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/lcd_module/module_psram.c")
	endif()

	target_sources(btAudioTrx  PRIVATE ${app_module_stream_src})	
	target_sources(btAudioTrx  PRIVATE ${app_module_vector_src})	
	target_sources(btAudioTrx  PRIVATE ${app_module_data_transfer_src})	
	add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/eq)
endif()

if((NOT compile_lib_only) AND CONFIG_REALTEK_APP_DASHBOARD_DEMO_SUPPORT)	
    HEADER_DIRECTORIES(app_module_headers_dir ./)
	set(app_module_lcd_driver_src "${CMAKE_CURRENT_SOURCE_DIR}/lcdc_driver/lcd_sh8601z_454_qspi.c" 
								  "${CMAKE_CURRENT_SOURCE_DIR}/lcdc_driver/lcd_st7801_368_448_qspi.c"
								  "${CMAKE_CURRENT_SOURCE_DIR}/lcdc_driver/lcd_st7265_800480_rgb.c"
								  "${CMAKE_CURRENT_SOURCE_DIR}/lcd_module/module_button.c"
								  "${CMAKE_CURRENT_SOURCE_DIR}/lcdc_driver/lcd_interface.c")
	target_include_directories(dashboard PRIVATE 
					${CMAKE_CURRENT_SOURCE_DIR}/led
					${CMAKE_CURRENT_SOURCE_DIR}/console
					${CMAKE_CURRENT_SOURCE_DIR}/vector
					${CMAKE_CURRENT_SOURCE_DIR}/data_transfer
					${CMAKE_CURRENT_SOURCE_DIR}/lcd_module
					${CMAKE_CURRENT_SOURCE_DIR}/lcdc_driver
					${CMAKE_CURRENT_SOURCE_DIR}/stream
					)


	target_sources(dashboard  PRIVATE ${app_module_lcd_module_src})
	target_sources(dashboard  PRIVATE ${app_module_lcd_driver_src})
	target_sources(dashboard  PRIVATE ${app_module_stream_src})	
	target_sources(dashboard  PRIVATE ${app_module_vector_src})	
	target_sources(dashboard  PRIVATE ${app_module_data_transfer_src})	
	add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/eq)
endif()


if((NOT compile_lib_only) AND CONFIG_REALTEK_APP_RVD_DEMO_SUPPORT)	
    HEADER_DIRECTORIES(app_module_headers_dir ./)
	set(app_module_lcd_driver_src 
								  "${CMAKE_CURRENT_SOURCE_DIR}/lcdc_driver/lcd_st7265_800480_rgb.c"
								  )
	target_include_directories(rvd PRIVATE 	
					${CMAKE_CURRENT_SOURCE_DIR}/lcdc_driver	
					)
	target_sources(rvd  PRIVATE ${app_module_lcd_driver_src})

endif()


if((NOT compile_lib_only) AND CONFIG_REALTEK_APP_TRANSCEIVER)	
    HEADER_DIRECTORIES(app_module_headers_dir ./)
	target_include_directories(transceiver PRIVATE ${app_module_headers_dir})

	target_sources(transceiver  PRIVATE 
						${CMAKE_CURRENT_SOURCE_DIR}/eq/eq_utils.c
						${CMAKE_CURRENT_SOURCE_DIR}/data_transfer/data_transfer.c
						${CMAKE_CURRENT_SOURCE_DIR}/lcd_module/module_psram.c
						${CMAKE_CURRENT_SOURCE_DIR}/led/led_module.c
						)
endif()