#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#
HEADER_DIRECTORIES(usb_inc_header_dir ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(usbLib ${usbLib_public_type} ${usb_inc_header_dir})


target_precompile_headers(usbLib ${usbLib_private_type}  ${CMAKE_CURRENT_SOURCE_DIR}/port_macro.h)

if(NOT compile_lib_only AND CONFIG_REALTEK_APP_BT_AUDIO_TRX)
target_include_directories(btAudioTrx ${usbLib_public_type} ${usb_inc_header_dir})
endif()

if(CONFIG_REALTEK_USB_HAL)
target_precompile_headers(usbHalLib ${usbHalLib_private_type}  ${CMAKE_CURRENT_SOURCE_DIR}/port_macro.h)
endif()