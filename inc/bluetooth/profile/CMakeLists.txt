#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

target_include_directories(upperstackLib INTERFACE ./)
target_include_directories(upperstackLib INTERFACE ./server)

if((NOT compile_lib_only) AND (CONFIG_REALTEK_BT_AUDIO_TRX_APP))
target_include_directories(btAudioTrx PRIVATE ./)
target_include_directories(btAudioTrx PRIVATE ./server)
endif()