/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#if F_APP_HONEY_GUI || F_APP_RVD_FEATURE_SUPPORT
#include <draw_img.h>
#include "gui_api.h"


extern void sw_acc_init(void);
extern void sw_acc_blit(draw_img_t *image, struct gui_dispdev *dc, gui_rect_t *rect);
extern void hw_acc_init(void);
extern void hw_acc_blit(draw_img_t *image, struct gui_dispdev *dc, gui_rect_t *rect);
static struct acc_engine acc =
{
    .blit = sw_acc_blit
};


void gui_port_acc_init(void)
{
#ifdef RTK_MODULE_VG_LITE
    acc.blit = hw_acc_blit;
#elif defined RTK_MODULE_RTK_PPE
    hw_acc_init();
    acc.blit = hw_acc_blit;
#elif defined RTK_MODULE_RTK_PPEV2
    hw_acc_init();
    acc.blit = hw_acc_blit;
#else
    sw_acc_init();
    acc.blit = sw_acc_blit;
#endif

    gui_acc_info_register(&acc);
}
#endif
