#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#
 
#app sources
file(GLOB_RECURSE  bt_pan_demo_app_srcs  ./*.c)
target_sources(btPanDemo PRIVATE ${bt_pan_demo_app_srcs})
HEADER_DIRECTORIES(bt_pan_demo_app_internal_headers ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(btPanDemo PRIVATE ${bt_pan_demo_app_internal_headers})

