/* Shipyard B. Page-local scenery, controls and palette upload.
 * Compact builds keep newspaper cuts in 26 and omit chart precaching.
 * GPL-2.0-or-later. */
#ifdef ST_NEWS_FULL_ART
#pragma bank 26
#else
#pragma bank 20
#endif
#include <gb/gb.h>
#include <gb/cgb.h>
#include "service_ui.h"
#include "dry_dock_tiles.h"

static const palette_color_t yard_inks[]={
    RGB(1,4,9), RGB(3,7,13), RGB(14,24,29), RGB(31,29,22),
    RGB(4,11,17), RGB(6,15,20), RGB(31,26,12), RGB(31,30,25),
    RGB(1,4,9), RGB(4,9,15), RGB(7,18,22), RGB(20,30,30),
    RGB(1,4,9), RGB(12,7,8), RGB(26,13,6), RGB(31,26,13),
    RGB(1,4,9), RGB(7,7,15), RGB(23,12,19), RGB(31,22,18)
};
static const palette_color_t meter_inks[]={
    RGB(1,4,9),RGB(3,10,14),RGB(6,18,18),RGB(15,30,23)
};

void st_draw_dry_dock(uint8_t ship,uint8_t retained) ST_GAME_BANKED {
    if(ship>=ST_BUYABLE_SHIPS)ship=ST_SHIP_GNAT;
    set_bkg_palette(0u,5u,yard_inks);
    set_bkg_palette(5u,1u,bay_colors+4u*ship);
    set_bkg_palette(6u,1u,meter_inks);
    VBK_REG=VBK_ATTRIBUTES;
    /* Split at tile 128 for signed tile addressing. */
    if(!(retained&ST_YARD_RETAIN_LOW)){
        set_bkg_data(0u,72u,bay_shared);
        set_bkg_data(72u,24u,bay_hulls+384u*ship);
        set_bkg_data(96u,32u,bay_controls);
    }
    if(!(retained&ST_YARD_RETAIN_HIGH))set_bkg_data(128u,105u,bay_controls+512u);
    set_bkg_tiles(12u,2u,8u,12u,bay_attrs);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(12u,2u,8u,12u,bay_map);
}
