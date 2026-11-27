#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#
if(CONFIG_RTL87X3G)
HEADER_DIRECTORIES(usb_host_header_dir ./)
target_include_directories(usbLib ${usbLib_public_type} ${usb_host_header_dir})

file(GLOB_RECURSE  usb_host_source_dir  ./*.c)
target_sources(usbLib ${usbLib_private_type} ${usb_host_source_dir})
endif()
