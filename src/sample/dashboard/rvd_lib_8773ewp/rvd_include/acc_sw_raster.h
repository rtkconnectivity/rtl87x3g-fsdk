/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef __ACC_SW_RASTER_H__
#define __ACC_SW_RASTER_H__

#include <guidef.h>
#include <draw_img.h>
#include <draw_path.h>


#ifdef __cplusplus
extern "C" {
#endif

void do_raster_no_rle(draw_img_t *image, struct gui_dispdev *dc, gui_rect_t *rect);
void do_raster_use_rle(draw_img_t *image, struct gui_dispdev *dc, gui_rect_t *rect);

#ifdef __cplusplus
}
#endif

#endif
