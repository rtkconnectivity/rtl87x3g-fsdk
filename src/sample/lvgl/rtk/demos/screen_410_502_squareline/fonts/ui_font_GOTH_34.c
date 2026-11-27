/*******************************************************************************
 * Size: 34 px
 * Bpp: 2
 * Opts: --pixel-order LSB --no-compress --extract-glyph-bitmap --stride 1 --bpp 2 --size 34 --font lvgl_font_src/Gotham-Black.otf -r 0x20-0x7F --format lvgl -o lvgl_output\ui_font_GOTH_34.c --no-prefilter --force-fast-kern-format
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

#ifndef UI_FONT_GOTH_34
#define UI_FONT_GOTH_34 1
#endif

#if UI_FONT_GOTH_34


#include "../root_image_lvgl/ui_resource.h"
/*-----------------
 *    BITMAPS
 *----------------*/

/*Glyph bitmap data is stored in external binary file: ui_font_GOTH_34_glyph_bitmap.bin
 *Define UI_FONT_GOTH_34_GLYPH_BITMAP_BIN as the memory address where the binary is loaded.*/
#ifndef UI_FONT_GOTH_34_GLYPH_BITMAP_BIN
#define UI_FONT_GOTH_34_GLYPH_BITMAP_BIN 0
#warning "Please define UI_FONT_GOTH_34_GLYPH_BITMAP_BIN to the flash memory address"
#endif

static const uint8_t * const glyph_bitmap = (const uint8_t *)UI_FONT_GOTH_34_GLYPH_BITMAP_BIN;

/*---------------------
 *  GLYPH DESCRIPTION
 *--------------------*/

static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {
    {.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0} /* id = 0 reserved */,
    {.bitmap_index = 0, .adv_w = 151, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 0, .adv_w = 176, .box_w = 9, .box_h = 24, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 72, .adv_w = 292, .box_w = 17, .box_h = 13, .ofs_x = 1, .ofs_y = 11},
    {.bitmap_index = 137, .adv_w = 384, .box_w = 23, .box_h = 24, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 281, .adv_w = 362, .box_w = 22, .box_h = 30, .ofs_x = 0, .ofs_y = -3},
    {.bitmap_index = 461, .adv_w = 489, .box_w = 29, .box_h = 24, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 653, .adv_w = 380, .box_w = 24, .box_h = 25, .ofs_x = 0, .ofs_y = -1},
    {.bitmap_index = 803, .adv_w = 154, .box_w = 8, .box_h = 13, .ofs_x = 1, .ofs_y = 11},
    {.bitmap_index = 829, .adv_w = 242, .box_w = 14, .box_h = 30, .ofs_x = 1, .ofs_y = -5},
    {.bitmap_index = 949, .adv_w = 242, .box_w = 13, .box_h = 30, .ofs_x = 1, .ofs_y = -5},
    {.bitmap_index = 1069, .adv_w = 231, .box_w = 14, .box_h = 13, .ofs_x = 0, .ofs_y = 11},
    {.bitmap_index = 1121, .adv_w = 348, .box_w = 18, .box_h = 18, .ofs_x = 2, .ofs_y = 3},
    {.bitmap_index = 1211, .adv_w = 154, .box_w = 9, .box_h = 12, .ofs_x = 0, .ofs_y = -5},
    {.bitmap_index = 1247, .adv_w = 222, .box_w = 12, .box_h = 6, .ofs_x = 1, .ofs_y = 8},
    {.bitmap_index = 1265, .adv_w = 154, .box_w = 8, .box_h = 7, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1279, .adv_w = 291, .box_w = 21, .box_h = 32, .ofs_x = -2, .ofs_y = -4},
    {.bitmap_index = 1471, .adv_w = 397, .box_w = 23, .box_h = 24, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1615, .adv_w = 230, .box_w = 13, .box_h = 24, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1711, .adv_w = 339, .box_w = 19, .box_h = 24, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1831, .adv_w = 338, .box_w = 20, .box_h = 24, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1951, .adv_w = 375, .box_w = 23, .box_h = 24, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 2095, .adv_w = 343, .box_w = 21, .box_h = 24, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 2239, .adv_w = 360, .box_w = 21, .box_h = 24, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 2383, .adv_w = 334, .box_w = 19, .box_h = 24, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 2503, .adv_w = 343, .box_w = 21, .box_h = 24, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 2647, .adv_w = 360, .box_w = 21, .box_h = 24, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 2791, .adv_w = 160, .box_w = 8, .box_h = 19, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 2829, .adv_w = 160, .box_w = 9, .box_h = 24, .ofs_x = 0, .ofs_y = -5},
    {.bitmap_index = 2901, .adv_w = 350, .box_w = 18, .box_h = 20, .ofs_x = 2, .ofs_y = 2},
    {.bitmap_index = 3001, .adv_w = 348, .box_w = 18, .box_h = 15, .ofs_x = 2, .ofs_y = 5},
    {.bitmap_index = 3076, .adv_w = 350, .box_w = 18, .box_h = 20, .ofs_x = 2, .ofs_y = 2},
    {.bitmap_index = 3176, .adv_w = 294, .box_w = 18, .box_h = 24, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 3296, .adv_w = 525, .box_w = 31, .box_h = 29, .ofs_x = 1, .ofs_y = -5},
    {.bitmap_index = 3528, .adv_w = 432, .box_w = 27, .box_h = 24, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 3696, .adv_w = 389, .box_w = 22, .box_h = 24, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 3840, .adv_w = 397, .box_w = 24, .box_h = 24, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 3984, .adv_w = 416, .box_w = 23, .box_h = 24, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 4128, .adv_w = 363, .box_w = 20, .box_h = 24, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 4248, .adv_w = 353, .box_w = 20, .box_h = 24, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 4368, .adv_w = 418, .box_w = 24, .box_h = 24, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 4512, .adv_w = 414, .box_w = 22, .box_h = 24, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 4656, .adv_w = 178, .box_w = 7, .box_h = 24, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 4704, .adv_w = 307, .box_w = 18, .box_h = 24, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 4824, .adv_w = 397, .box_w = 24, .box_h = 24, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 4968, .adv_w = 335, .box_w = 19, .box_h = 24, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 5088, .adv_w = 472, .box_w = 26, .box_h = 24, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 5256, .adv_w = 427, .box_w = 23, .box_h = 24, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 5400, .adv_w = 452, .box_w = 26, .box_h = 24, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 5568, .adv_w = 366, .box_w = 21, .box_h = 24, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 5712, .adv_w = 452, .box_w = 27, .box_h = 25, .ofs_x = 1, .ofs_y = -1},
    {.bitmap_index = 5887, .adv_w = 391, .box_w = 22, .box_h = 24, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 6031, .adv_w = 355, .box_w = 22, .box_h = 24, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 6175, .adv_w = 359, .box_w = 22, .box_h = 24, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 6319, .adv_w = 412, .box_w = 23, .box_h = 24, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 6463, .adv_w = 413, .box_w = 26, .box_h = 24, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 6631, .adv_w = 608, .box_w = 38, .box_h = 24, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 6871, .adv_w = 398, .box_w = 25, .box_h = 24, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 7039, .adv_w = 393, .box_w = 26, .box_h = 24, .ofs_x = -1, .ofs_y = 0},
    {.bitmap_index = 7207, .adv_w = 380, .box_w = 22, .box_h = 24, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 7351, .adv_w = 249, .box_w = 13, .box_h = 29, .ofs_x = 2, .ofs_y = -5},
    {.bitmap_index = 7467, .adv_w = 291, .box_w = 21, .box_h = 32, .ofs_x = -1, .ofs_y = -4},
    {.bitmap_index = 7659, .adv_w = 249, .box_w = 13, .box_h = 29, .ofs_x = 1, .ofs_y = -5},
    {.bitmap_index = 7775, .adv_w = 272, .box_w = 15, .box_h = 7, .ofs_x = 1, .ofs_y = 17},
    {.bitmap_index = 7803, .adv_w = 326, .box_w = 22, .box_h = 4, .ofs_x = -1, .ofs_y = -5},
    {.bitmap_index = 7827, .adv_w = 272, .box_w = 11, .box_h = 7, .ofs_x = 2, .ofs_y = 20},
    {.bitmap_index = 7848, .adv_w = 326, .box_w = 19, .box_h = 19, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 7943, .adv_w = 368, .box_w = 21, .box_h = 25, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 8093, .adv_w = 310, .box_w = 19, .box_h = 19, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 8188, .adv_w = 368, .box_w = 21, .box_h = 25, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 8338, .adv_w = 329, .box_w = 20, .box_h = 19, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 8433, .adv_w = 220, .box_w = 14, .box_h = 25, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 8533, .adv_w = 368, .box_w = 21, .box_h = 24, .ofs_x = 1, .ofs_y = -5},
    {.bitmap_index = 8677, .adv_w = 345, .box_w = 19, .box_h = 25, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 8802, .adv_w = 163, .box_w = 8, .box_h = 25, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 8852, .adv_w = 164, .box_w = 10, .box_h = 30, .ofs_x = -1, .ofs_y = -5},
    {.bitmap_index = 8942, .adv_w = 328, .box_w = 20, .box_h = 25, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 9067, .adv_w = 163, .box_w = 8, .box_h = 25, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 9117, .adv_w = 528, .box_w = 31, .box_h = 19, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 9269, .adv_w = 345, .box_w = 19, .box_h = 19, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 9364, .adv_w = 357, .box_w = 22, .box_h = 19, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 9478, .adv_w = 368, .box_w = 21, .box_h = 24, .ofs_x = 1, .ofs_y = -5},
    {.bitmap_index = 9622, .adv_w = 368, .box_w = 21, .box_h = 24, .ofs_x = 1, .ofs_y = -5},
    {.bitmap_index = 9766, .adv_w = 233, .box_w = 14, .box_h = 19, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 9842, .adv_w = 280, .box_w = 17, .box_h = 19, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 9937, .adv_w = 234, .box_w = 14, .box_h = 24, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 10033, .adv_w = 345, .box_w = 19, .box_h = 19, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 10128, .adv_w = 340, .box_w = 21, .box_h = 19, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 10242, .adv_w = 468, .box_w = 29, .box_h = 19, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 10394, .adv_w = 320, .box_w = 20, .box_h = 19, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 10489, .adv_w = 341, .box_w = 21, .box_h = 24, .ofs_x = 0, .ofs_y = -5},
    {.bitmap_index = 10633, .adv_w = 306, .box_w = 18, .box_h = 19, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 10728, .adv_w = 267, .box_w = 15, .box_h = 30, .ofs_x = 1, .ofs_y = -5},
    {.bitmap_index = 10848, .adv_w = 193, .box_w = 6, .box_h = 32, .ofs_x = 3, .ofs_y = -4},
    {.bitmap_index = 10912, .adv_w = 267, .box_w = 15, .box_h = 30, .ofs_x = 1, .ofs_y = -5},
    {.bitmap_index = 11032, .adv_w = 275, .box_w = 15, .box_h = 8, .ofs_x = 1, .ofs_y = 7}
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
    0, 0, 0, 0, 0, 1, 0, 2,
    0, 3, 0, 4, 0, 5, 6, 7,
    8, 9, 0, 10, 11, 12, 13, 14,
    15, 16, 17, 18, 19, 0, 0, 0,
    0, 0, 20, 21, 22, 23, 24, 25,
    26, 0, 0, 27, 28, 29, 0, 0,
    30, 31, 32, 33, 34, 35, 36, 37,
    38, 39, 40, 41, 42, 43, 0, 0,
    0, 0, 44, 45, 46, 0, 47, 48,
    49, 50, 0, 0, 51, 0, 50, 50,
    52, 45, 49, 53, 54, 55, 49, 56,
    57, 58, 59, 60, 61, 0, 0, 0
};

/*Map glyph_ids to kern right classes*/
static const uint8_t kern_right_class_mapping[] =
{
    0, 0, 0, 0, 0, 0, 0, 1,
    0, 0, 2, 3, 0, 4, 5, 4,
    6, 7, 8, 9, 10, 11, 12, 13,
    14, 15, 16, 17, 17, 0, 0, 0,
    18, 0, 19, 0, 20, 0, 0, 0,
    20, 0, 0, 21, 0, 0, 0, 0,
    20, 0, 20, 0, 22, 23, 24, 25,
    26, 27, 28, 29, 0, 30, 31, 0,
    0, 0, 32, 0, 33, 34, 33, 35,
    36, 0, 37, 38, 0, 39, 40, 40,
    33, 40, 41, 40, 42, 43, 44, 45,
    46, 47, 48, 49, 0, 0, 50, 0
};

/*Kern values between classes*/
static const int8_t kern_class_values[] =
{
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, -5, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -30, 0, -31, -26, 0, -35, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, -11, -5,
    0, -11, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -16,
    -8, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, -16, -16, 0, -11,
    0, 16, 0, 0, -16, -8, 0, 0,
    -4, -4, 0, -1, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -54, 0, -44, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, -5, -11, -8,
    0, -8, 0, 0, 0, 0, -8, -5,
    5, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, -11, -31,
    0, 0, 0, 0, 0, -11, 0, 0,
    0, 0, 0, -11, 0, 0, -27, -4,
    -33, -27, 0, -35, 0, 0, 0, 0,
    -5, -3, -4, -3, 0, 4, 0, 0,
    -3, 0, -7, 0, -23, -19, 0, -12,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -16, 0, -5, 0, 0, 0, -22,
    0, 0, 0, 0, -22, 0, -5, 0,
    -45, 0, -22, -19, -27, -44, -16, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, -8, -5,
    -16, -8, -5, 0, 0, 0, 0, 0,
    0, 0, -11, -31, 0, 0, 0, 0,
    0, -11, 0, 0, 0, 0, 0, -16,
    0, 0, -54, -8, -65, -54, 0, -71,
    0, 0, 0, 0, -5, -3, -8, -5,
    0, 0, 0, 0, -3, 0, -14, 0,
    -46, -33, 0, -27, 0, 0, 0, 0,
    0, 0, 0, -87, -20, 5, -11, -5,
    -52, -11, -20, -5, -8, -11, 0, 0,
    -65, -22, -71, -16, 0, 0, 0, 0,
    0, 0, -11, 0, 0, -36, -44, -38,
    -14, -38, 0, 0, 0, -27, -38, -46,
    -11, -27, -27, -27, -27, -27, -33, 0,
    0, 0, 0, -11, 0, -19, 0, -8,
    -5, -11, 0, 0, 0, -14, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, -8, 0, 0, -3,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -5, 0, 0, 0, 0, 3, -3,
    0, -11, 0, -3, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -11, 0, -11, 0, 0,
    0, 0, 0, -16, 0, -5, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, -9, 0, 0,
    -5, -3, 0, 0, 0, -16, 0, -3,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -5,
    0, -5, 0, -5, 0, 0, -3, -8,
    0, -9, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -54,
    -16, -76, -11, 8, -8, -11, -46, -14,
    -11, 0, -5, -8, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -5, 0, -3, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -5, 0, -14, 0, -3,
    -5, -9, 0, -3, 0, -8, 0, -3,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -4, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -3, 0, -11, -9, 0, -22, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, -3, 0, -11, -9, 0, -22,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -54, 0, -22, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -33,
    -11, -24, 0, -5, -49, -15, -54, -49,
    -11, -60, 0, -65, 0, 0, -12, -14,
    -11, -14, 0, 0, 0, 0, -14, 0,
    -22, -7, -39, -30, -4, -28, 0, 0,
    8, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -3, 0, 0, 0, 0, -5, 0,
    -11, -8, -11, -16, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, -5, -5, 0, -5,
    0, 0, 0, 0, 0, 0, -5, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, -3, -11, 0, 0,
    0, 0, -5, -5, -5, -11, 0, 0,
    0, 0, -5, -5, -3, -5, 0, 0,
    0, 0, -5, 0, 0, 0, -11, -11,
    -5, -11, 0, 0, 0, -16, 0, -16,
    0, -22, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, -11, -27, 0,
    -22, -5, -19, 0, -24, -22, -30, -35,
    -19, -22, -11, -3, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -4, 0, -5, -4, 0, -11, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -3, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, -3, -5,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, -5, -5, 0, -5, 0, 0,
    -8, 0, 0, -35, 0, -38, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 5, -44, 0, -60, 0, 0, 0,
    0, 0, 0, 0, -5, 0, 0, -15,
    -8, -5, 0, -5, 0, 0, 0, 0,
    -5, -5, 0, 0, -7, -5, -3, -9,
    -8, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -5, 0, 0, 0, 0,
    -5, 0, -14, -11, -5, -16, 0, -8,
    0, 5, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, -5, -1,
    0, -5, 0, 0, 0, 0, 0, -8,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, -14, 0,
    -11, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, -27, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -11, -30, 0, -5, -5, -12, -16, -16,
    0, -16, 0, 0, 0, -5, -19, -15,
    -11, -14, 0, 0, 0, 0, -15, 0,
    -16, -11, -33, -27, -3, -27, 0, 0,
    0, 0, -44, 0, -14, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -33, 0, -22, 0, 0, -54, -11,
    -63, -54, 0, -71, 0, -65, 0, 0,
    -5, -3, -11, -3, 0, 0, 0, 0,
    -3, 0, -14, 0, -35, -27, 0, -33,
    0, 0, 0, -16, 0, -16, 0, -22,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -11, -24, 0, -16, -3,
    -16, 0, -24, -22, -28, -35, -17, -22,
    -11, -3, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -4, 0, 0, -11, 0, 0, 0, -49,
    0, -35, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, -38, 0,
    -54, 0, 0, 0, -5, -3, -20, -9,
    -8, 0, 0, -8, -3, 0, 8, 0,
    0, 0, 0, 0, 0, 0, 8, 3,
    5, 5, 3, 5, 0, 0, 0, -5,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -11,
    0, 0, 0, 0, -16, 0, -24, -22,
    0, -35, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, -7, 0, -3, 0, 0, 0,
    -11, -8, 0, -14, 0, 0, 0, 0,
    -5, -3, 5, -3, 0, 0, 0, 0,
    -3, 0, 5, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -5, -8, 0, 0, -5,
    -11, 0, -16, -14, -14, -16, -5, -11,
    0, 0, 0, 0, -4, 0, 0, 0,
    0, 0, 0, 0, -5, 0, -11, -7,
    -8, -11, -3, 0, -27, 0, 0, -54,
    -45, -52, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, -3, 0, -49, -16,
    -60, -8, 0, 0, 0, 0, 0, 0,
    -5, 0, 0, -38, -50, -44, -11, -42,
    -3, -3, -1, -19, -44, -38, -5, -15,
    -19, -16, -22, -19, -24, 0, 0, 0,
    0, -8, 0, -8, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -15, 0, -11, 0, 0, 0, 0, 0,
    -5, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, -3, 0, 0, 0,
    -26, 0, 0, -65, -22, -65, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -11, 0, -54, -24, -65, -14, 0, 0,
    -5, -5, -11, -11, -5, 0, 0, -41,
    -41, -38, -12, -38, -5, -5, -3, -23,
    -38, -34, -11, -23, -19, -16, -24, -20,
    -30, 0, -22, 0, 0, -54, -19, -54,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, -9, 0, -49, -22, -57, -11,
    0, 0, -5, -5, -8, -11, -5, 0,
    0, -38, -36, -33, -14, -33, -4, -4,
    -3, -22, -33, -33, -11, -22, -16, -16,
    -19, -17, -27, 0, -5, 0, 0, 0,
    -27, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, -8, -11, -28,
    -5, -16, 0, -5, -11, -8, 0, -16,
    0, 0, 0, -5, -24, -22, -11, -22,
    -3, -3, -3, 0, -22, 0, -15, -11,
    -27, -22, -3, -22, 0, 0, -35, 0,
    0, -71, -44, -63, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, -22, 0,
    -60, -35, -72, -19, 0, 0, -11, -11,
    -16, -11, -5, 0, 0, -54, -60, -57,
    -22, -57, -5, -5, -3, -39, -57, -54,
    -16, -39, -33, -30, -35, -33, -41, 0,
    0, 0, 0, 0, -16, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -16, 0, -5, 0, 0,
    0, 0, 0, 0, -5, 0, 0, 0,
    -11, -8, -3, -8, 0, 0, 0, 0,
    -8, 0, 0, 0, -8, -7, 0, -7,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, -11, -5, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -5, -11, -11, 0, 0, 0, 16,
    0, 0, -11, -8, 0, 0, -11, -11,
    -5, -5, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -22,
    0, 0, -52, -8, -65, -54, 0, -63,
    0, 0, 0, 0, 0, 0, -5, 0,
    0, 16, 0, 0, 0, 0, -16, 0,
    -38, -33, 0, -33, 0, 0, 0, 0,
    -8, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -19,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -41, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -3, 0, -15, -11, 0, -14, 0, 0,
    0, -16, -8, -3, 0, -3, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -20, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, -38, -11, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, -3, 0, -14, -11, -16, -14,
    -8, -8, 0, -8, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -8, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -22,
    0, 0, -8, -5, 0, -5, 0, 0,
    0, 0, -5, 0, 0, 0, -5, -3,
    -5, -5, 0, 0, 0, -16, -11, -3,
    0, -3, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, -22, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -44, -11, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -14, -14, -16, -14, -8, -5, 0, 16,
    16, -24, 0, -24, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 19,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 16, 11, -8, -5, -5,
    0, -5, 0, 0, 0, 0, -5, 0,
    0, 0, 0, 0, 0, 0, -5, 16,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, -27, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, -8, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -16, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -41,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, -11, -8,
    0, -8, 0, 0, 0, 0, 0, 0,
    -11, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -22, 0, -5, -16, -15, 0, -16,
    0, 0, 0, 0, -15, -3, -5, -5,
    -11, -11, 0, -9, 0, 0, 0, -16,
    -11, -5, 0, -3, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -27,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -44, -11, 0, 0, 0,
    -3, 0, 0, 0, 0, 0, 0, -1,
    -3, 0, -16, -14, -19, -16, -11, -8,
    0, 0, 11, -35, 0, -33, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, -16, 0, -14,
    -5, -5, 0, -5, 0, 0, 0, 0,
    -5, 0, 0, 0, 0, 0, 0, 0,
    -5, 0, 0, -11, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -19, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -41,
    -8, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -5, -5, 0, -12, -8,
    -14, -11, -5, -5, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -22, 0, 0, -8, -8, 0, -8,
    0, 0, 0, 0, -8, 0, 0, 0,
    0, 0, 0, 0, 0, 0, -5, -4,
    0, -46, -8, -39, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -5,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -27, -11, -16, -17, -15,
    0, -15, 0, 0, 0, 0, -15, -11,
    0, 0, -8, -8, -5, -9, -3, -5,
    -4, -4, 0, -33, -5, -33, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -5, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, -27, -11, -14,
    -14, -11, 0, -11, 0, 0, 0, 0,
    -11, -8, 0, 0, -8, -5, -5, -8,
    -3, -5, 0, 0, 0, 0, -16, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -8, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, -27,
    -5, -8, -19, -16, 0, -16, 0, 0,
    0, 0, -16, -11, -4, 0, -5, -5,
    0, -5, 0, -5, -5, -4, 0, -46,
    -8, -38, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, -5, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, -27, -11, -16, -16, -14, 0, -14,
    0, 0, 0, 0, -14, -11, 0, 0,
    -8, -5, -5, -8, -3, -5, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -24, 0, 0, -8, -8,
    0, -8, 0, 0, 0, 0, -8, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, -11, -5, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -8, -8, 0, -5, 0, 19, 0, 0,
    -8, -5, 0, 0, -5, -5, -5, -5,
    -5, 0
};

/*Collect the kern class' data in one place*/
static const lv_font_fmt_txt_kern_classes_t kern_classes =
{
    .class_pair_values   = kern_class_values,
    .left_class_mapping  = kern_left_class_mapping,
    .right_class_mapping = kern_right_class_mapping,
    .left_class_cnt      = 61,
    .right_class_cnt     = 50,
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
const lv_font_t ui_font_GOTH_34 = {
#else
lv_font_t ui_font_GOTH_34 = {
#endif
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,    /*Function pointer to get glyph's data*/
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,    /*Function pointer to get glyph's bitmap*/
    .line_height = 33,          /*The maximum line height required by the font*/
    .base_line = 5,             /*Baseline measured from the bottom of the line*/
#if !(LVGL_VERSION_MAJOR == 6 && LVGL_VERSION_MINOR == 0)
    .subpx = LV_FONT_SUBPX_NONE,
#endif
#if LV_VERSION_CHECK(7, 4, 0) || LVGL_VERSION_MAJOR >= 8
    .underline_position = -5,
    .underline_thickness = 1,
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



#endif /*#if UI_FONT_GOTH_34*/
