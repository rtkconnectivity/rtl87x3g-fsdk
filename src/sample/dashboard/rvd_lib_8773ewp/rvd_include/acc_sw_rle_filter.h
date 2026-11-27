/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef __ACC_SW_RLE_FILTER_H__
#define __ACC_SW_RLE_FILTER_H__

#include <guidef.h>
#include <draw_img.h>
#include <draw_path.h>


#ifdef __cplusplus
extern "C" {
#endif

void rle_filter_blit_2_rgb565(draw_img_t *image, struct gui_dispdev *dc,
                              struct gui_rect *rect);

#ifdef __cplusplus
}
#endif

#endif
