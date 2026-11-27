/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef __GUI_PAGELISTVIEW_H__
#define __GUI_PAGELISTVIEW_H__
#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================*
 *                        Header Files
 *============================================================================*/
#include "guidef.h"
#include "gui_api.h"
#include "gui_img.h"


/*============================================================================*
 *                         Types
 *============================================================================*/

/** @brief  Pagelistview widget structure */
typedef struct gui_pagelistview
{
    gui_obj_t base;
    gui_img_t *top_mask;
    gui_img_t *bottom_mask;
    int16_t top_mask_border;
    int16_t bottom_mask_border;
} gui_pagelistview_t;


/*============================================================================*
 *                         Constants
 *============================================================================*/


/*============================================================================*
 *                         Macros
 *============================================================================*/


/*============================================================================*
 *                         Variables
 *============================================================================*/


/*============================================================================*
 *                         Functions
 *============================================================================*/

/**
 * @brief Create a pagelistview widget.
 *
 * @param parent parent of this widget
 * @param name name of this widget
 * @param x x of this widget
 * @param y y of this widget
 * @param w w of this widget
 * @param h h of this widget
 * @return gui_pagelistview_t*
 */
gui_pagelistview_t *gui_pagelistview_create(void       *parent,
                                            const char *name,
                                            int16_t     x,
                                            int16_t     y,
                                            int16_t     w,
                                            int16_t     h);

/**
 * @brief Add a top mask to the pagelistview.
 *
 * @param this pagelistview
 * @param mask_bottom top mask pickture, should be created by app
 * @return gui_img_t*
 */
void gui_pagelistview_add_top_mask(gui_pagelistview_t *this, gui_img_t *mask_top);

/**
 * @brief Add a bottom mask to the pagelistview.
 *
 * @param this pagelistview
 * @param mask_bottom bottom mask pickture, should be created by app
 * @return
 */
void gui_pagelistview_add_bottom_mask(gui_pagelistview_t *this, gui_img_t *mask_bottom);


#ifdef __cplusplus
}
#endif

#endif
