/*******************************************************************************
 * Size: 30 px
 * Bpp: 2
 * Opts: --pixel-order LSB --no-compress --extract-glyph-bitmap --stride 1 --bpp 2 --size 30 --font lvgl_font_src/HONORSansCN-Medium.ttf -r 0x20-0x7F --format lvgl -o lvgl_output\ui_font_HONOR_M_30.c --no-prefilter --force-fast-kern-format
 ******************************************************************************/

#ifdef __has_include
    #if __has_include("lvgl.h")
        #ifndef LV_LVGL_H_INCLUDE_SIMPLE
            #define LV_LVGL_H_INCLUDE_SIMPLE
        #endif
    #endif
#endif

#ifdef LV_LVGL_H_INCLUDE_SIMPLE
    #include "lvgl.h"
#else
    #include "lvgl/lvgl.h"
#endif

#if !LV_VERSION_CHECK(9, 3, 0)
#error "At least LVGL v9.3 is required to use the stride attribute of the fonts"
#endif

#ifndef UI_FONT_HONOR_M_30
#define UI_FONT_HONOR_M_30 1
#endif

#if UI_FONT_HONOR_M_30


#include "../root_image_lvgl/ui_resource.h"
/*-----------------
 *    BITMAPS
 *----------------*/

/*Glyph bitmap data is stored in external binary file: ui_font_HONOR_M_30_glyph_bitmap.bin
 *Define UI_FONT_HONOR_M_30_GLYPH_BITMAP_BIN as the memory address where the binary is loaded.*/
#ifndef UI_FONT_HONOR_M_30_GLYPH_BITMAP_BIN
#define UI_FONT_HONOR_M_30_GLYPH_BITMAP_BIN 0
#warning "Please define UI_FONT_HONOR_M_30_GLYPH_BITMAP_BIN to the flash memory address"
#endif

static const uint8_t * const glyph_bitmap = (const uint8_t *)UI_FONT_HONOR_M_30_GLYPH_BITMAP_BIN;

/*---------------------
 *  GLYPH DESCRIPTION
 *--------------------*/

static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {
    {.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0} /* id = 0 reserved */,
    {.bitmap_index = 0, .adv_w = 115, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 0, .adv_w = 144, .box_w = 5, .box_h = 23, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 46, .adv_w = 165, .box_w = 8, .box_h = 9, .ofs_x = 1, .ofs_y = 14},
    {.bitmap_index = 64, .adv_w = 302, .box_w = 19, .box_h = 23, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 179, .adv_w = 269, .box_w = 17, .box_h = 28, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 319, .adv_w = 425, .box_w = 25, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 480, .adv_w = 335, .box_w = 21, .box_h = 23, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 618, .adv_w = 83, .box_w = 3, .box_h = 9, .ofs_x = 1, .ofs_y = 14},
    {.bitmap_index = 627, .adv_w = 146, .box_w = 8, .box_h = 29, .ofs_x = 1, .ofs_y = -3},
    {.bitmap_index = 685, .adv_w = 146, .box_w = 8, .box_h = 29, .ofs_x = 0, .ofs_y = -3},
    {.bitmap_index = 743, .adv_w = 226, .box_w = 14, .box_h = 13, .ofs_x = 0, .ofs_y = 10},
    {.bitmap_index = 795, .adv_w = 284, .box_w = 17, .box_h = 17, .ofs_x = 0, .ofs_y = 2},
    {.bitmap_index = 880, .adv_w = 120, .box_w = 5, .box_h = 10, .ofs_x = 1, .ofs_y = -5},
    {.bitmap_index = 900, .adv_w = 237, .box_w = 13, .box_h = 3, .ofs_x = 1, .ofs_y = 9},
    {.bitmap_index = 912, .adv_w = 134, .box_w = 5, .box_h = 5, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 922, .adv_w = 198, .box_w = 12, .box_h = 23, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 991, .adv_w = 280, .box_w = 15, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1083, .adv_w = 280, .box_w = 9, .box_h = 23, .ofs_x = 3, .ofs_y = 0},
    {.bitmap_index = 1152, .adv_w = 280, .box_w = 15, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1244, .adv_w = 280, .box_w = 15, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1336, .adv_w = 280, .box_w = 15, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1428, .adv_w = 280, .box_w = 15, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1520, .adv_w = 280, .box_w = 16, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1612, .adv_w = 280, .box_w = 15, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1704, .adv_w = 280, .box_w = 16, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1796, .adv_w = 280, .box_w = 16, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1888, .adv_w = 144, .box_w = 5, .box_h = 17, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 1922, .adv_w = 143, .box_w = 5, .box_h = 22, .ofs_x = 2, .ofs_y = -5},
    {.bitmap_index = 1966, .adv_w = 311, .box_w = 17, .box_h = 19, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 2061, .adv_w = 283, .box_w = 17, .box_h = 8, .ofs_x = 0, .ofs_y = 6},
    {.bitmap_index = 2101, .adv_w = 311, .box_w = 17, .box_h = 19, .ofs_x = 2, .ofs_y = 1},
    {.bitmap_index = 2196, .adv_w = 250, .box_w = 15, .box_h = 23, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 2288, .adv_w = 385, .box_w = 24, .box_h = 23, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 2426, .adv_w = 331, .box_w = 21, .box_h = 23, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 2564, .adv_w = 313, .box_w = 17, .box_h = 23, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 2679, .adv_w = 334, .box_w = 20, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 2794, .adv_w = 353, .box_w = 19, .box_h = 23, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 2909, .adv_w = 293, .box_w = 16, .box_h = 23, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 3001, .adv_w = 270, .box_w = 15, .box_h = 23, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 3093, .adv_w = 343, .box_w = 20, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 3208, .adv_w = 338, .box_w = 19, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 3323, .adv_w = 111, .box_w = 5, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 3369, .adv_w = 239, .box_w = 13, .box_h = 23, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 3461, .adv_w = 306, .box_w = 18, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 3576, .adv_w = 261, .box_w = 16, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 3668, .adv_w = 416, .box_w = 24, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 3806, .adv_w = 341, .box_w = 19, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 3921, .adv_w = 380, .box_w = 22, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 4059, .adv_w = 303, .box_w = 17, .box_h = 23, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 4174, .adv_w = 380, .box_w = 22, .box_h = 25, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 4324, .adv_w = 320, .box_w = 18, .box_h = 23, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 4439, .adv_w = 272, .box_w = 17, .box_h = 23, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 4554, .adv_w = 282, .box_w = 18, .box_h = 23, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 4669, .adv_w = 344, .box_w = 18, .box_h = 23, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 4784, .adv_w = 315, .box_w = 20, .box_h = 23, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 4899, .adv_w = 468, .box_w = 29, .box_h = 23, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 5083, .adv_w = 304, .box_w = 19, .box_h = 23, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 5198, .adv_w = 297, .box_w = 19, .box_h = 23, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 5313, .adv_w = 276, .box_w = 17, .box_h = 23, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 5428, .adv_w = 149, .box_w = 7, .box_h = 29, .ofs_x = 3, .ofs_y = -3},
    {.bitmap_index = 5486, .adv_w = 198, .box_w = 12, .box_h = 23, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 5555, .adv_w = 149, .box_w = 6, .box_h = 29, .ofs_x = 0, .ofs_y = -3},
    {.bitmap_index = 5613, .adv_w = 283, .box_w = 17, .box_h = 13, .ofs_x = 0, .ofs_y = 10},
    {.bitmap_index = 5678, .adv_w = 256, .box_w = 16, .box_h = 3, .ofs_x = 0, .ofs_y = -3},
    {.bitmap_index = 5690, .adv_w = 160, .box_w = 7, .box_h = 5, .ofs_x = 1, .ofs_y = 20},
    {.bitmap_index = 5700, .adv_w = 261, .box_w = 14, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 5768, .adv_w = 290, .box_w = 17, .box_h = 24, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 5888, .adv_w = 246, .box_w = 16, .box_h = 17, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 5956, .adv_w = 289, .box_w = 17, .box_h = 24, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 6076, .adv_w = 266, .box_w = 16, .box_h = 17, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 6144, .adv_w = 149, .box_w = 10, .box_h = 24, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 6216, .adv_w = 287, .box_w = 17, .box_h = 23, .ofs_x = 0, .ofs_y = -6},
    {.bitmap_index = 6331, .adv_w = 276, .box_w = 15, .box_h = 24, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 6427, .adv_w = 122, .box_w = 5, .box_h = 23, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 6473, .adv_w = 116, .box_w = 8, .box_h = 29, .ofs_x = -2, .ofs_y = -6},
    {.bitmap_index = 6531, .adv_w = 257, .box_w = 16, .box_h = 24, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 6627, .adv_w = 108, .box_w = 4, .box_h = 24, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 6651, .adv_w = 438, .box_w = 25, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 6770, .adv_w = 276, .box_w = 15, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 6838, .adv_w = 279, .box_w = 17, .box_h = 17, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 6923, .adv_w = 291, .box_w = 17, .box_h = 23, .ofs_x = 1, .ofs_y = -6},
    {.bitmap_index = 7038, .adv_w = 291, .box_w = 17, .box_h = 23, .ofs_x = 0, .ofs_y = -6},
    {.bitmap_index = 7153, .adv_w = 177, .box_w = 11, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 7204, .adv_w = 224, .box_w = 14, .box_h = 17, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 7272, .adv_w = 177, .box_w = 11, .box_h = 22, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 7338, .adv_w = 271, .box_w = 14, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 7406, .adv_w = 240, .box_w = 15, .box_h = 17, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 7474, .adv_w = 371, .box_w = 23, .box_h = 17, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 7576, .adv_w = 266, .box_w = 17, .box_h = 17, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 7661, .adv_w = 244, .box_w = 16, .box_h = 23, .ofs_x = 0, .ofs_y = -6},
    {.bitmap_index = 7753, .adv_w = 232, .box_w = 14, .box_h = 17, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 7821, .adv_w = 148, .box_w = 10, .box_h = 29, .ofs_x = 0, .ofs_y = -3},
    {.bitmap_index = 7908, .adv_w = 110, .box_w = 3, .box_h = 26, .ofs_x = 2, .ofs_y = -1},
    {.bitmap_index = 7934, .adv_w = 148, .box_w = 9, .box_h = 29, .ofs_x = 0, .ofs_y = -3},
    {.bitmap_index = 8021, .adv_w = 283, .box_w = 16, .box_h = 5, .ofs_x = 1, .ofs_y = 8}
};

/*---------------------
 *  CHARACTER MAPPING
 *--------------------*/



/*Collect the unicode lists and glyph_id offsets*/
static const lv_font_fmt_txt_cmap_t cmaps[] =
{
    {
        .range_start = 32, .range_length = 95, .glyph_id_start = 1,
        .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY
    }
};

/*-----------------
 *    KERNING
 *----------------*/

/*Map glyph_ids to kern left classes*/
static const uint8_t kern_left_class_mapping[] =
{
    0, 0, 0, 1, 0, 0, 0, 2,
    1, 0, 0, 0, 0, 3, 0, 3,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 4, 5, 6, 7, 0, 8,
    0, 0, 0, 0, 9, 10, 0, 0,
    7, 11, 12, 13, 0, 14, 15, 16,
    17, 18, 19, 20, 21, 0, 0, 0,
    0, 0, 22, 23, 24, 0, 25, 26,
    0, 27, 28, 29, 30, 29, 27, 27,
    23, 23, 31, 32, 33, 34, 35, 36,
    37, 38, 39, 40, 41, 0, 0, 0
};

/*Map glyph_ids to kern right classes*/
static const uint8_t kern_right_class_mapping[] =
{
    0, 0, 0, 1, 0, 0, 0, 0,
    1, 0, 2, 0, 0, 3, 0, 3,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 4, 0, 5, 0, 0, 0,
    5, 0, 0, 6, 0, 0, 0, 0,
    5, 0, 5, 0, 7, 8, 9, 10,
    11, 12, 13, 14, 0, 0, 15, 0,
    0, 0, 16, 17, 18, 18, 18, 19,
    18, 20, 21, 22, 23, 24, 25, 25,
    18, 26, 18, 25, 27, 28, 29, 30,
    31, 32, 33, 34, 0, 0, 35, 0
};

/*Kern values between classes*/
static const int8_t kern_class_values[] =
{
    0, 0, 0, -19, 0, -29, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -7, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, -24, 0, 0,
    0, 0, -19, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -19, 0, 0, 0, -5, -1, 0,
    -33, -1, -20, -10, 0, -24, 0, 0,
    -1, 0, -2, 0, 0, -1, 0, -1,
    0, 0, 0, 0, -2, -2, -3, -3,
    0, -3, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -19, 0, -6, 0, 0,
    -10, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -1, 0, 0, 0, 0, 0, 0,
    0, 0, -4, 0, 0, 0, -13, 0,
    0, 0, 0, -7, 0, 0, 0, 0,
    0, 0, -1, -1, -2, 0, 0, -1,
    0, -1, 0, 0, -2, -2, -2, -2,
    0, 0, 0, 0, -23, -5, 0, 0,
    0, -24, 0, -6, 0, 0, -19, -10,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -1, 0, 0, 0, 0, 0, -24,
    -12, 0, -38, 0, 0, 0, 0, 0,
    0, 0, 0, 0, -18, 0, -18, 0,
    0, 0, 0, 0, 0, 0, 0, -10,
    0, 0, 0, 0, -2, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -12,
    0, -17, 0, 0, 0, 0, 0, 0,
    0, 0, -2, -2, -2, -4, -4, 0,
    -4, 0, 0, -35, 0, 0, 0, -19,
    0, 0, -43, 0, -37, -24, 0, -38,
    0, 0, 0, 0, -17, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -13,
    -22, -27, 0, -22, 0, 0, 0, 0,
    -34, -28, 0, -17, 0, 0, 0, 0,
    0, 0, 0, 0, 0, -19, 0, -16,
    0, 0, 0, 0, 0, 0, 0, 0,
    -1, 0, 0, 0, 0, -1, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -18, 0, -7, 0, 0, -14, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -5, -10, 0, -22, 0, -6, -10, 0,
    -14, -8, 0, -2, 0, -15, 0, 0,
    -2, -1, 0, 0, -1, 0, -2, 0,
    -1, -1, 0, 0, -1, 0, 0, 0,
    0, -34, -26, -16, -44, 0, 0, 0,
    0, 0, 0, -2, 0, 0, -25, 0,
    -8, 0, 0, -19, -1, 0, 0, -32,
    0, -38, -23, -32, -17, -18, -18, -17,
    -19, 0, 0, 0, -14, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -2, 0, -1, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -1, 0, 0, 0, 0, 0, -34,
    -33, -10, -40, 0, 0, 0, 0, 0,
    0, 0, 0, 0, -26, 0, -26, 0,
    0, 0, 0, 0, 0, -2, -2, -20,
    0, -19, -1, -1, -2, -1, -2, 0,
    0, 0, -24, -10, 0, -29, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -18,
    0, -15, 0, 0, 0, 0, 0, 0,
    -2, -2, -2, 0, 0, -1, 0, 0,
    -1, -2, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, -11, 0, -16, 0, 0, 0,
    0, 0, 0, 0, 0, -6, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -34, -37, -10, -40, 0, 0, 0, 0,
    0, 0, 0, 0, 0, -27, 0, -48,
    0, 0, -10, 0, 0, 0, -35, -3,
    -34, 0, -25, -12, -12, -13, -12, -12,
    0, 0, 0, 0, 0, -10, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -8, 0, -19, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 2, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -4, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, -1, -1, -1, -1,
    0, 0, 0, 0, 0, -2, 0, 0,
    0, 0, 0, -3, 0, 0, -6, 0,
    0, 0, 0, 0, 0, 0, 0, -1,
    0, 0, 0, 0, 0, 0, 0, -9,
    -7, -10, -5, -1, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, -2, 0,
    0, -5, 0, 0, -1, 0, -1, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, -1, 0, -1, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -4, 0, 0, -6, 0, 0, -1,
    0, 0, 0, 0, 0, 0, 0, 0,
    -1, 0, 0, 0, 0, -2, -1, -6,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 13, 0, 16, 0, 12, 16,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 15, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, -4, 0, 0, -4, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -2, -5, 0, -2, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 20, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -1, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -4, 0, 0, -5, 0, 0, -5, 0,
    -13, 0, -1, -10, -2, 0, 0, -6,
    -1, -6, 0, 0, 0, 0, 0, -9,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -2, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -19,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, -18, 0, -17, 0,
    0, -2, -2, 0, 0, 0, 0, -4,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -4,
    0, -3, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -8, 0, -10, -9, -10,
    -10, 0, 0, 2, 18, 0, 0, 0,
    0, 0, 0, 0, 24, 0, 0, -1,
    0, 20, 0, 4, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 1, 0,
    0, 0, 0, 0, 0, 18, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -2,
    0, 0, -3, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, -1, 0, 0,
    0, 0, 0, -24, 0, 0, 0, 0,
    0, 0, -1, 0, 0, -3, 0, 0,
    -2, 0, -10, 0, 0, 0, -1, 0,
    0, 0, 0, -2, 0, 0, 0, 0,
    -5, 0, 0, 0, 0, 0, -19, 0,
    0, 0, 0, 0, 0, -1, 0, 0,
    -3, 0, 0, -11, 0, -8, 0, 0,
    0, 0, 0, 0, 0, 0, -2, 0,
    0, -3, -4, -4, -3, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -2, 0, 0, -4, 0, 0, -13, 0,
    -10, 0, 0, -1, 0, 0, 0, -1,
    0, -6, 0, -1, -5, -5, 0, 0,
    0, 0, 0, 0, -24, 0, 0, 0,
    0, -2, 0, -1, 0, 0, -3, 0,
    0, -2, 0, -7, 1, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -2, -5, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, -2, 0,
    0, -3, 0, 0, -4, 0, -9, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 7, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0
};

/*Collect the kern class' data in one place*/
static const lv_font_fmt_txt_kern_classes_t kern_classes =
{
    .class_pair_values   = kern_class_values,
    .left_class_mapping  = kern_left_class_mapping,
    .right_class_mapping = kern_right_class_mapping,
    .left_class_cnt      = 41,
    .right_class_cnt     = 35,
};

/*--------------------
 *  ALL CUSTOM DATA
 *--------------------*/

#if LVGL_VERSION_MAJOR == 8
/*Store all the custom data of the font*/
static  lv_font_fmt_txt_glyph_cache_t cache;
#endif

#if LVGL_VERSION_MAJOR >= 8
static const lv_font_fmt_txt_dsc_t font_dsc = {
#else
static lv_font_fmt_txt_dsc_t font_dsc = {
#endif
    .glyph_bitmap = glyph_bitmap,
    .glyph_dsc = glyph_dsc,
    .cmaps = cmaps,
    .kern_dsc = &kern_classes,
    .kern_scale = 16,
    .cmap_num = 1,
    .bpp = 2,
    .kern_classes = 1,
    .bitmap_format = 0,
#if LVGL_VERSION_MAJOR == 8
    .cache = &cache
#endif
    .stride = 1
};



/*-----------------
 *  PUBLIC FONT
 *----------------*/

/*Initialize a public general font descriptor*/
#if LVGL_VERSION_MAJOR >= 8
const lv_font_t ui_font_HONOR_M_30 = {
#else
lv_font_t ui_font_HONOR_M_30 = {
#endif
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,    /*Function pointer to get glyph's data*/
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,    /*Function pointer to get glyph's bitmap*/
    .line_height = 32,          /*The maximum line height required by the font*/
    .base_line = 6,             /*Baseline measured from the bottom of the line*/
#if !(LVGL_VERSION_MAJOR == 6 && LVGL_VERSION_MINOR == 0)
    .subpx = LV_FONT_SUBPX_NONE,
#endif
#if LV_VERSION_CHECK(7, 4, 0) || LVGL_VERSION_MAJOR >= 8
    .underline_position = -2,
    .underline_thickness = 2,
#endif

#if LV_VERSION_CHECK(9, 3, 0)
    .static_bitmap = 1,    /*Bitmaps are stored as const so they are always static if not compressed */
#endif

    .dsc = &font_dsc,          /*The custom font data. Will be accessed by `get_glyph_bitmap/dsc` */
#if LV_VERSION_CHECK(8, 2, 0) || LVGL_VERSION_MAJOR >= 9
    .fallback = NULL,
#endif
    .user_data = NULL,
};



#endif /*#if UI_FONT_HONOR_M_30*/
