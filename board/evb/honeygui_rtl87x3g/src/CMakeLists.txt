#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

file(GLOB_RECURSE  honeygui_app_srcs  "*.c" "*.cpp")
# HEADER_DIRECTORIES(honeygui_app_headers ./)
file(GLOB_RECURSE honeygui_app_remove_srcs
    "${CMAKE_CURRENT_SOURCE_DIR}/ports/lvgl_port/lv_port_disp.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/ports/lvgl_port/lv_port_fs.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/ports/lvgl_port/lv_port_indev.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/bsp/startup_rtl.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/bsp/system_rtl87x3.c"
    # Optional demo code that is not part of the Keil project either: the Edge
    # Impulse SDK is a third-party download that is not shipped with the SDK,
    # and the Lite3D / ThorVG examples are written against another GUI revision.
    "${CMAKE_CURRENT_SOURCE_DIR}/edgeimpuls/ei_main.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/edgeimpuls/ei_port.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/lite3D/lite3d_example.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/tvg/tvg_example.cpp"
)
list(REMOVE_ITEM   honeygui_app_srcs ${honeygui_app_remove_srcs})

target_sources(honeygui PRIVATE ${honeygui_app_srcs})
# target_include_directories(honeygui PRIVATE ${honeygui_app_headers})
target_include_directories(honeygui PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/
                                    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/application
                                    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/gui_lib/include
                                    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tvg/include
                                    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/application/root_image
                                    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/ports/realgui_port
                                    )
