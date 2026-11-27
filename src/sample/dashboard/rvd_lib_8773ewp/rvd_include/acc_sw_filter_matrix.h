/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */
#ifndef __ACC_SW_FILTER_MATRIX_H__
#define __ACC_SW_FILTER_MATRIX_H__

#include <draw_img.h>
#include <stdio.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void filter_matrix_blit_2_rgb565(draw_img_t *image, struct gui_dispdev *dc,
                                 gui_rect_t *rect);
void filter_matrix_blit_2_rgb888(draw_img_t *image, struct gui_dispdev *dc,
                                 gui_rect_t *rect);
void filter_matrix_blit_2_argb8888(draw_img_t *image, struct gui_dispdev *dc,
                                   gui_rect_t *rect);

#ifdef __cplusplus
}
#endif

#endif
