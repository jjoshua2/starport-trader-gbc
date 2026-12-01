/* Native art-first moon offer experiment. GPL-2.0-or-later. */
#pragma bank 32
#include <gb/gb.h>
#include <gb/cgb.h>
#include "event_art.h"
#include "ui_colors.h"
#include "moon_offer_tiles.h"
#if ST_MOON_OFFER_COUNT > 128u
#error Moon art exceeds its disjoint VRAM allocation
#endif
static const palette_color_t moon_palette[8]={
    RGB(1,4,9),RGB(6,11,19),RGB(14,23,25),RGB(27,31,29),
    RGB(5,9,15),RGB(10,14,20),RGB(21,22,20),RGB(31,27,19)
};
void st_draw_moon_offer_art(void) __banked {
    set_bkg_palette(6u,2u,moon_palette);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,ST_MOON_OFFER_COUNT,moon_offer_tiles);
    set_bkg_tiles(0u,2u,20u,8u,moon_offer_attrs);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,2u,20u,8u,moon_offer_map);
    st_ui_color_row(10u,ST_UI_HEADING);
}
