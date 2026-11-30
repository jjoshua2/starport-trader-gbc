/* Original static ending vignettes; GPL-2.0-or-later. */
#pragma bank 4
#include <gb/gb.h>
#include <gb/cgb.h>
#include "ui_colors.h"
#include "ending_art.h"
#include "ending_tiles.h"
#define SPACE RGB(2,4,10)
static const palette_color_t art_palette[3][4]={
    {SPACE,RGB(13,10,8),RGB(25,19,8),RGB(31,28,17)},
    {SPACE,RGB(13,5,9),RGB(24,10,12),RGB(31,24,16)},
    {SPACE,RGB(5,11,19),RGB(11,23,25),RGB(23,31,30)}
};
static const palette_color_t text_palette[3][4]={
    {SPACE,RGB(13,9,23),RGB(23,18,28),RGB(31,27,17)},
    {SPACE,RGB(13,8,18),RGB(25,15,19),RGB(31,24,19)},
    {SPACE,RGB(6,13,20),RGB(15,23,28),RGB(25,30,31)}
};
void st_draw_ending_art(uint8_t kind) __banked {
    if(kind>2u)kind=2u;
    /* Bank 1 patterns, palette 6: never overwrite the console font.
     * Shared attribute cleanup restores later title/menu rendering. */
    st_ui_colors_claim();
    set_bkg_palette(0u,1u,text_palette[kind]);
    set_bkg_palette(6u,1u,art_palette[kind]);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,ST_ENDING_TILE_COUNT,ending_patterns);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(1u,2u,18u,6u,ending_maps[kind]);
    fill_bkg_rect_attributes(1u,2u,18u,6u,14u);
    VBK_REG=VBK_TILES;
}
