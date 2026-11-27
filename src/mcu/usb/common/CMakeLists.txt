#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#
HEADER_DIRECTORIES(usb_header_dir ./)
target_include_directories(usbLib ${usbLib_public_type} ${usb_header_dir})

file(GLOB_RECURSE  usb_source_dir  ./*.c)
target_sources(usbLib ${usbLib_private_type} ${usb_source_dir})

if(CONFIG_RTL87X3G)
target_precompile_headers(usbLib ${usbLib_private_type}  ${CMAKE_CURRENT_SOURCE_DIR}/usb_portable.h)
endif()