#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

file(GLOB_RECURSE  eq_sources  ./*.c)
HEADER_DIRECTORIES(eq_headers ${CMAKE_CURRENT_SOURCE_DIR})

if(CONFIG_REALTEK_BT_AUDIO_TRX_APP)
target_sources(btAudioTrx PUBLIC ${eq_sources})
target_include_directories(btAudioTrx PUBLIC ${eq_headers})
endif()

if(CONFIG_REALTEK_APP_DASHBOARD_DEMO_SUPPORT)
target_sources(dashboard PUBLIC ${eq_sources})
target_include_directories(dashboard PUBLIC ${eq_headers})
endif()
