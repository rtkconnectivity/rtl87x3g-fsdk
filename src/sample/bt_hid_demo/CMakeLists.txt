#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#
 
#app sources
file(GLOB_RECURSE  bt_hid_demo_app_srcs  ./*.c)
target_sources(btHidDemo PRIVATE ${bt_hid_demo_app_srcs})
HEADER_DIRECTORIES(bt_hid_demo_app_internal_headers ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(btHidDemo PRIVATE ${bt_hid_demo_app_internal_headers})

