#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

if(CONFIG_RTL87X3E)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/rtl87x3e)
endif()

if(CONFIG_RTL87X3EP)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/rtl87x3ep)
endif()

if(CONFIG_RTL87X3G)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/rtl87x3g)
endif()


if(CONFIG_RTL87X3D)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/rtl87x3d)
endif()