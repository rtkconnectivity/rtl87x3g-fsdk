#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#
HEADER_DIRECTORIES(usb_hal_utility_header_dir ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(usbHalLib ${usbHalLib_public_type} ${usb_hal_utility_header_dir})
target_include_directories(usbHalLib ${usbHalLib_public_type} ${CMAKE_CURRENT_SOURCE_DIR}/../../common)
target_include_directories(usbHalLib ${usbHalLib_public_type} ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../../hal/inc/bb2ultra)


file(GLOB_RECURSE  usb_utility_source_dir  ${CMAKE_CURRENT_SOURCE_DIR}/*.c)
file(GLOB_RECURSE  usb_utility_remove_source_dir  ${CMAKE_CURRENT_SOURCE_DIR}/rtk_usb/usb_phy_utility.c
												  ${CMAKE_CURRENT_SOURCE_DIR}/usb_dc_xfer_slave.c)
list(REMOVE_ITEM usb_utility_source_dir ${usb_utility_remove_source_dir})
target_sources(usbHalLib ${usbHalLib_private_type} ${usb_utility_source_dir})

target_precompile_headers(usbHalLib ${usbHalLib_private_type}  ${CMAKE_CURRENT_SOURCE_DIR}/port_macro_int.h)
target_precompile_headers(usbHalLib ${usbHalLib_private_type}  ${CMAKE_CURRENT_SOURCE_DIR}/../../common/usb_portable.h)

