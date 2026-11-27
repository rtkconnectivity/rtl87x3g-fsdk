/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

#include <thorvg.h>
#include <gui_api.h>
#include <gui_img.h>
#include "gui_components_init.h"




extern "C"
{
    static uint32_t *buffer = NULL;


    static int tvg_example(void)
    {
        gui_log("ThorVG Version:\n");

        // Initialize the ThorVG engine
        tvg::Initializer::init(0);
        gui_log("ThorVG Version LINE = %d\n", __LINE__);

        // A canvas target buffer
#define WIDTH 400
#define HEIGHT 400

        buffer = (uint32_t *)gui_lower_malloc(WIDTH * HEIGHT * sizeof(uint32_t) + 8);
        memset(buffer, 0x00, WIDTH * HEIGHT * sizeof(uint32_t));
        uint32_t start = gui_ms_get();

        // Generate a canvas
        auto canvas = tvg::SwCanvas::gen();
        // Setup the canvas target
        canvas->target(buffer + 2, WIDTH, WIDTH, HEIGHT, tvg::ColorSpace::ARGB8888);
#if 1


        // Generate a shape
        auto circle = tvg::Shape::gen();
        // Append a circle to the shape (cx, cy, rx, ry)
        circle->appendCircle(200, 200, 200, 200);

        // Generate a radial gradient
        auto fill = tvg::RadialGradient::gen();
        // Set the radial gradient geometry info (cx, cy, radius)

        fill->radial(200, 200, 200, 200, 200, 0);   //cx, cy, r, fx, fy, fr


        // Gradient colors
        tvg::Fill::ColorStop colorStops[2];
        // 1st color values (offset, r, g, b, a)
        colorStops[0] = {0.0, 255, 255, 255, 255};
        // 2nd color values (offset, r, g, b, a)
        colorStops[1] = {1.0, 0, 0, 0, 255};
        // Set the gradient colors info
        fill->colorStops(colorStops, 2);


        // Set the shape fill
        circle->fill(fill);


        // Push the shape into the canvas
        canvas->push(circle);
        canvas->draw();
        canvas->sync();
#else




        // Generate a shape
        auto rect = tvg::Shape::gen();
        // Append a rounded rectangle to the shape (x, y, w, h, rx, ry)
        rect->appendRect(0, 0, 400, 400, 200, 200);
        // Set the shape's color to (r, g, b)

        rect->fill(100, 0, 0);
        // Push the shape into the canvas
        canvas->push(rect);
        canvas->draw();
        canvas->sync();
#endif


        uint32_t end = gui_ms_get();
        gui_log("ThorVG Version LINE = %d, time = %d\n", __LINE__, end - start);

        gui_rgb_data_head_t *head = (gui_rgb_data_head_t *)buffer;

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

        gui_log("ThorVG Version LINE = %d\n", __LINE__);
        gui_img_create_from_mem(gui_obj_get_root(),  "img_1_test", (void *)buffer, 0, 0, 0, 0);


        return 0;
    }
    GUI_INIT_APP_EXPORT(tvg_example);


}

