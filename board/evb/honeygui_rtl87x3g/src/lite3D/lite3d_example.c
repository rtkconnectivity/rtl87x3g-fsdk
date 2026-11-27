/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#include "string.h"
#include "stdio.h"
#include "stdlib.h"
#include "math.h"
#include "l3.h"
#include "desc.txt"
#include "gui_components_init.h"
#include "gui_api.h"
#include "guidef.h"
#include <gui_img.h>



static int frame_counter = 0;
static float wing_angle = 0.0f;
static float butterfly_x = 0.0f;
static float butterfly_y = 0.0f;
static float butterfly_z = 0.0f;
static float butterfly_rz = 0.0f;

bool is_moving_to_target = false;
static float target_dx = 0.0f;
static float target_dy = 0.0f;
static float source_dx = 0.0f;
static float source_dy = 0.0f;
static float move_speed = 0.02f;
static float wing_time = 0.0f;
void update_animation()
{
    frame_counter++;
    wing_time += 0.1f;
    wing_angle = 50.0f * sinf(wing_time);
    butterfly_z = 5.0f * sinf(frame_counter * 0.05f);
}

static void butterfly_global_cb(l3_model_t *this)
{
    l3_camera_UVN_initialize(&this->camera, l3_4d_point(0, 0, 20), l3_4d_point(0, 0, 0), 1,
                             32767,
                             90, this->viewPortWidth, this->viewPortHeight);

    l3_world_initialize(&this->world, butterfly_x, butterfly_y, butterfly_z, 0, 0, butterfly_rz,
                        5);

}

static l3_4x4_matrix_t butterfly_face_cb(l3_model_t *this, size_t face_index/*face offset*/)
{
    l3_4x4_matrix_t face_matrix;
    l3_4x4_matrix_t transform_matrix;

    if (face_index == 0)
    {
        l3_calculator_4x4_matrix(&face_matrix, 0, 0, 0, l3_4d_point(0, 0, 0), l3_4d_vector(0, 1, 0),
                                 wing_angle, 1);
    }
    else if (face_index == 1)
    {
        l3_calculator_4x4_matrix(&face_matrix, 0, 0, 0, l3_4d_point(0, 0, 0), l3_4d_vector(0, 1, 0),
                                 -wing_angle, 1);
    }
    else if (face_index == 2)
    {
        l3_calculator_4x4_matrix(&face_matrix, 0, 0, 0, l3_4d_point(0, 0, 0), l3_4d_vector(0, 1, 0),
                                 wing_angle, 1);
    }
    else if (face_index == 3)
    {
        l3_calculator_4x4_matrix(&face_matrix, 0, 0, 0, l3_4d_point(0, 0, 0), l3_4d_vector(0, 1, 0),
                                 -wing_angle, 1);
    }
    else
    {
        l3_calculator_4x4_matrix(&face_matrix, 0, 0, 0, l3_4d_point(0, 0, 0), l3_4d_vector(0, 1, 0), 0,
                                 1);
    }

    transform_matrix = l3_4x4_matrix_mul(face_matrix, this->world);

    return transform_matrix;

}

#define WIDTH 400
#define HEIGHT 400

static int app_init(void)
{
    l3_model_t *butterfly_3d = l3_create_model((void *)_acdesc, LITE_3D_DRAW_FRONT_ONLY, WIDTH,
                                               HEIGHT);


    l3_set_global_transform(butterfly_3d, (l3_global_transform_cb)butterfly_global_cb);
    l3_set_face_transform(butterfly_3d, (l3_face_transform_cb)butterfly_face_cb);



    static uint8_t *canvas = NULL;
    canvas = gui_lower_malloc(WIDTH * HEIGHT * sizeof(uint32_t) + 8);

    uint32_t start = gui_ms_get();
    l3_push(butterfly_3d);
    uint32_t end = gui_ms_get();
    gui_log("ThorVG Version LINE = %d, time = %d\n", __LINE__, end - start);

    l3_set_target_canvas(butterfly_3d, 0, 0, WIDTH, HEIGHT, 32/*LITE_RGB565*/, canvas + 8);
    l3_draw(butterfly_3d);

    gui_rgb_data_head_t *head = (gui_rgb_data_head_t *)canvas;

    head->scan = 0;
    head->align = 0;
    head->resize = 0;//0-no resize;1-50%(x&y);2-70%;3-80%
    head->compress = 0;
    head->rsvd = 0;
    head->type = ARGB8888;
    head->version = 0;
    head->rsvd2 = 0;
    head->w = WIDTH;
    head->h = HEIGHT;

    gui_img_create_from_mem(gui_obj_get_root(),  "img_1_test", (void *)canvas, 0, 0, 0, 0);


    return 0;

}

GUI_INIT_APP_EXPORT(app_init);



