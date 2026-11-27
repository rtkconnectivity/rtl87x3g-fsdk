#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

if(CONFIG_REALTEK_BT_AUDIO_TRX_APP)
	HEADER_DIRECTORIES(bt_audio_trx_io_hal ${CMAKE_CURRENT_SOURCE_DIR})
	target_include_directories(btAudioTrx PRIVATE ${bt_audio_trx_io_hal})
	file(GLOB_RECURSE  bt_audio_trx_io_sources  ${CMAKE_CURRENT_SOURCE_DIR}/common/*.c)
	target_sources(btAudioTrx PRIVATE ${bt_audio_trx_io_sources})
	
	if(CONFIG_RTL87X3EP)
		file(GLOB_RECURSE  bt_audio_trx_io_ep_sources  ${CMAKE_CURRENT_SOURCE_DIR}/rtl87x3ep/*.c)
		target_sources(btAudioTrx PRIVATE ${bt_audio_trx_io_ep_sources})
	elseif(CONFIG_RTL87X3E)
		file(GLOB_RECURSE  bt_audio_trx_io_e_sources  ${CMAKE_CURRENT_SOURCE_DIR}/rtl87x3e/*.c)
		target_sources(btAudioTrx PRIVATE ${bt_audio_trx_io_e_sources})
	elseif(CONFIG_RTL87X3D)
		file(GLOB_RECURSE  bt_audio_trx_io_e_sources  ${CMAKE_CURRENT_SOURCE_DIR}/rtl87x3d/*.c)
		target_sources(btAudioTrx PRIVATE ${bt_audio_trx_io_e_sources})
	elseif(CONFIG_RTL87X3G)
		file(GLOB_RECURSE  bt_audio_trx_io_g_sources  ${CMAKE_CURRENT_SOURCE_DIR}/rtl87x3g/*.c)
		target_sources(btAudioTrx PRIVATE ${bt_audio_trx_io_g_sources})
	endif()
endif()


if(CONFIG_REALTEK_APP_DASHBOARD_DEMO_SUPPORT)
	target_sources(dashboard PRIVATE 
					${CMAKE_CURRENT_SOURCE_DIR}/common/hal_dma_internal.c
					${CMAKE_CURRENT_SOURCE_DIR}/common/hal_gpio.c
					${CMAKE_CURRENT_SOURCE_DIR}/common/hal_i2c.c
					${CMAKE_CURRENT_SOURCE_DIR}/common/hal_pinmux.c
					${CMAKE_CURRENT_SOURCE_DIR}/common/hw_tim.c)
					
	target_sources(dashboard PRIVATE 
					${CMAKE_CURRENT_SOURCE_DIR}/rtl87x3ep/hal_gpio_int.c)

endif()
