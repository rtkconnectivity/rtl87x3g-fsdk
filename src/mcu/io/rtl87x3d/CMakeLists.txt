#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

if(CONFIG_REALTEK_BT_AUDIO_TRX_APP)
#	file(GLOB_RECURSE  bt_audio_trx_io_e_sources  ${CMAKE_CURRENT_SOURCE_DIR}/rtl87x3d/*.c)
	target_sources(btAudioTrx PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/rtl876x_pinmux.c
									  ${CMAKE_CURRENT_SOURCE_DIR}/rtl876x_gdma.c
									  ${CMAKE_CURRENT_SOURCE_DIR}/rtl876x_rcc.c
									  ${CMAKE_CURRENT_SOURCE_DIR}/rtl876x_tim.c
									  ${CMAKE_CURRENT_SOURCE_DIR}/rtl876x_uart.c
									  ${CMAKE_CURRENT_SOURCE_DIR}/rtl876x_i2c.c
									  ${CMAKE_CURRENT_SOURCE_DIR}/rtl876x_gpio.c
									  ${CMAKE_CURRENT_SOURCE_DIR}/rtl876x_adc.c
									  ${CMAKE_CURRENT_SOURCE_DIR}/rtl876x_qdec.c
									  ${CMAKE_CURRENT_SOURCE_DIR}/rtl876x_ir.c
									  ${CMAKE_CURRENT_SOURCE_DIR}/rtl876x_spi.c)
endif()