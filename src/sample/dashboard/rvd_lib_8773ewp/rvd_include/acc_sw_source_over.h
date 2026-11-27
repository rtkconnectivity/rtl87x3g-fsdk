/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */
#ifndef __ACC_SW_SOURCE_OVER_H__
#define __ACC_SW_SOURCE_OVER_H__

#include <guidef.h>
#include <draw_img.h>
#include <draw_path.h>



#ifdef __cplusplus
extern "C" {
#endif

void rect_2_argb8888(draw_img_t *image, struct gui_dispdev *dc, gui_rect_t *rect);

void rect_2_rgb565(draw_img_t *image, struct gui_dispdev *dc, gui_rect_t *rect);

#ifdef __cplusplus
}
#endif

#endif
