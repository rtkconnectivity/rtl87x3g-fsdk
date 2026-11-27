/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#include <draw_img.h>
#include "gui_port.h"
#include "gui_api.h"

/* acc_engine carries pointers to the ops tables (gui_blit_ops_t / gui_idu_ops_t),
 * which is the layout of the current HoneyGUI revision. Both toolchains are kept
 * on that revision:
 *   - GCC links src/gui_lib/gcc/libgui.a  (built from sdk/src/sample/gui/realgui)
 *   - Keil links src/gui_lib/lib/gui.lib  (must be rebuilt from the same
 *     revision with sdk/src/sample/gui/lib/armclang, SOC=RTL8773G)
 * The PPE blit / IDU ops are provided by
 * sdk/src/mcu/display/bindings/honeygui/hardware_engine/PPE/rtl8773g/acc_ppe.c.
 * The JPEG (JPU) and MVE blur ops are only compiled into the Keil project, not
 * into the GCC target, so they are not registered here to keep both builds
 * behaving the same. */
extern gui_blit_ops_t hw_acc_blit_ops;
extern gui_idu_ops_t hw_acc_idu_ops;

static acc_engine_t acc =
{
    .blit = &hw_acc_blit_ops,
    .idu = &hw_acc_idu_ops,
    .enable_thread_sync = false,
};


void gui_port_acc_init(void)
{
    gui_acc_info_register(&acc);
}
