/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/*============================================================================*
 *               Define to prevent recursive inclusion
 *============================================================================*/
#ifndef __GUI_EQ_H__
#define __GUI_EQ_H__
#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================*
 *                        Header Files
 *============================================================================*/
#include "guidef.h"
#include "gui_api.h"


/*============================================================================*
 *                         Types
 *============================================================================*/

/** @brief  ... */
typedef struct gui_eq
{
    gui_obj_t base;
    float x;
    float y;
    float w;
    float h;
    float t;
} gui_eq_t;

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
 * @brief
 *
 * @param parent
 * @param name
 * @param x
 * @param y
 * @param w
 * @param h
 * @return gui_eq_t*
 */
gui_eq_t *gui_eq_create(void       *parent,
                        const char *name,
                        int16_t     x,
                        int16_t     y,
                        int16_t     w,
                        int16_t     h);
/**
 * @brief
 *
 * @param this
 * @param x
 * @param y
 * @param w
 * @param h
 * @param t
 */
void gui_eq_set(gui_eq_t *this, float x, float y, float w, float h, float t);



#ifdef __cplusplus
}
#endif

#endif
