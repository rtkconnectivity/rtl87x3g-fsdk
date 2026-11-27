#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

HEADER_DIRECTORIES(btm_externel_dir ./)
target_include_directories(btmLib ${btmLib_public_type} ${framework_public_dicts})
target_include_directories(remoteLib ${remoteLib_public_type} ${framework_public_dicts})
target_include_directories(audioLib ${audioLib_public_type} ${framework_public_dicts})
target_include_directories(sysmLib ${sysmLib_public_type} ${framework_public_dicts})
target_include_directories(consoleLib ${consoleLib_public_type} ${framework_public_dicts})