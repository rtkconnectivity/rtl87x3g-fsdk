#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#
HEADER_DIRECTORIES(usb_hal_utility_header_dir ${CMAKE_CURRENT_SOURCE_DIR}/utility)
target_include_directories(usbHalLib ${usbHalLib_public_type} ${usb_hal_utility_header_dir})

HEADER_DIRECTORIES(usb_hal_core_header_dir ${CMAKE_CURRENT_SOURCE_DIR}/core)
target_include_directories(usbHalLib ${usbHalLib_public_type} ${usb_hal_core_header_dir})

if(CONFIG_RTL87X3E)
    HEADER_DIRECTORIES(usb_hal_87x3e_header_dir ${CMAKE_CURRENT_SOURCE_DIR}/87x3e)
    target_include_directories(usbHalLib ${usbHalLib_public_type} ${usb_hal_87x3e_header_dir})
elseif(CONFIG_RTL87X3D)
    HEADER_DIRECTORIES(usb_hal_87x3d_header_dir ${CMAKE_CURRENT_SOURCE_DIR}/87x3d)
    target_include_directories(usbHalLib ${usbHalLib_public_type} ${usb_hal_87x3d_header_dir})
endif()

file(GLOB_RECURSE  usb_utility_source_dir  ${CMAKE_CURRENT_SOURCE_DIR}/utility/*.c)
target_sources(usbHalLib ${usbHalLib_private_type} ${usb_utility_source_dir})

target_precompile_headers(usbHalLib ${usbHalLib_private_type}  ${CMAKE_CURRENT_SOURCE_DIR}/core/port_macro_int.h)

file(GLOB_RECURSE  usb_core_source_dir  ./core/*.c)
target_sources(usbHalLib ${usbHalLib_private_type} ${usb_core_source_dir})

if(CONFIG_RTL87X3E)
    file(GLOB_RECURSE  usb_87x3e_source_dir  ./87x3e/*.c)
    target_sources(usbHalLib ${usbHalLib_private_type} ${usb_87x3e_source_dir})
elseif(CONFIG_RTL87X3D)
    file(GLOB_RECURSE  usb_87x3d_source_dir  ./87x3d/*.c)
    target_sources(usbHalLib ${usbHalLib_private_type} ${usb_87x3d_source_dir})
endif()

