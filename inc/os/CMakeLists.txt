#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

HEADER_DIRECTORIES(hal_public_inc_directory ${CMAKE_CURRENT_SOURCE_DIR})
include_directories(${hal_public_inc_directory})
target_include_directories(halLib ${halLib_public_type} ${hal_public_inc_directory})
target_include_directories(romLib INTERFACE ${hal_public_inc_directory})