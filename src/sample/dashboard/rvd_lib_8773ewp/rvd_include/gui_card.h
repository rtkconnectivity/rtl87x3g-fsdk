/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#ifndef __GUI_CARD_H__
#define __GUI_CARD_H__
#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================*
 *                        Header Files
 *============================================================================*/
#include "guidef.h"
#include "gui_fb.h"
#include "gui_cardview.h"

/*============================================================================*
 *                         Types
 *============================================================================*/

typedef struct
{
    float scale;
    float location;
    uint8_t opacity;
} gui_card_status_t;

/** @brief  card structure */
typedef struct
{
    gui_obj_t base;
    gui_card_status_t status;
    int16_t ay;//absolute value
    int32_t id;
} gui_card_t;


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
 * @brief Create a card widget.
 * @param parent The father widget it nested in.
 * @param filename This tab widget's name.
 * @param x The X-axis coordinate of the widget.
 * @param y The Y-axis coordinate of the widget.
 * @param w The width of the widget.
 * @param h The height of the widget.
 * @return Return the widget object pointer.
 */
gui_card_t *gui_card_create(void       *parent,
                            const char *name,
                            int16_t     x,
                            int16_t     y,
                            int16_t     w,
                            int16_t     h);


#ifdef __cplusplus
}
#endif

#endif
