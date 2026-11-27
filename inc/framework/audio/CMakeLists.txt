#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

if(CONFIG_RTL87X3G)
HEADER_DIRECTORIES(framework_audio_externel_dir ../)
else()
HEADER_DIRECTORIES(framework_audio_externel_dir ./)
endif()
target_include_directories(audioLib ${audioLib_public_type} ${framework_audio_externel_dir})
target_include_directories(audioLib ${audioLib_public_type} ${framework_audio_externel_dir})