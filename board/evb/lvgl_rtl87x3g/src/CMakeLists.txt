#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#
# Source set mirrors the files listed in mdk/project.uvprojx for this board:
# application/main.c, application/app_lower_init.c and ports/lvglv9_port/*.c.
# The LCD driver, assets and demo glue are provided by sdk/src/sample/lvgl
# through the lvgl / lvgl_demos / lvgl_examples libraries.
file(GLOB_RECURSE  lvgl_app_srcs  "*.c" "*.cpp")

HEADER_DIRECTORIES(lvgl_app_headers ./)
file(GLOB_RECURSE lvgl_app_remove_srcs
    "${CMAKE_CURRENT_SOURCE_DIR}/application/app_io_resource_init.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/bsp/startup_rtl.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/bsp/system_rtl87x3.c"
)
list(REMOVE_ITEM   lvgl_app_srcs ${lvgl_app_remove_srcs})

target_sources(LVGL PRIVATE ${lvgl_app_srcs})
target_include_directories(LVGL PRIVATE ${lvgl_app_headers})
