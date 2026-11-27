#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/app)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/ble_mgr)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bluetooth)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/filesystem)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/framework)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/hal)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/service)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/os)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/platform)

if(CONFIG_RTL87X3EP)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/rtl87x3ep)
elseif(CONFIG_RTL87X3D)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/rtl87x3d)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/usb)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/usb/hal)
elseif(CONFIG_RTL87X3E)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/rtl87x3e)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/usb)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/usb/hal)
elseif(CONFIG_RTL87X3G)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/rtl87x3g)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/usb)
	check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/usb/hal)
endif()

