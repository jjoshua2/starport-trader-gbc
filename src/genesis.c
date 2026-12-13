/* Galaxy generation. GPL-2.0-or-later. */
#pragma bank 17
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "approach.h"
#include "ui_colors.h"
#include "genesis_tiles.h"

#define NIGHT RGB(1,2,7)
static const palette_color_t dusk[][4]={
    {NIGHT,RGB(6,7,17),RGB(12,20,29),RGB(26,31,31)},
    {NIGHT,RGB(7,6,17),RGB(19,15,30),RGB(30,27,31)},
    {NIGHT,RGB(7,8,18),RGB(10,23,31),RGB(25,31,31)},
    {NIGHT,RGB(6,7,16),RGB(25,12,11),RGB(31,26,12)},
    {NIGHT,RGB(8,6,18),RGB(26,17,26),RGB(31,31,25)}
};
void st_genesis(void) __banked {
    st_ui_colors_begin(1u);
    set_bkg_palette(3u,5u,dusk[0]);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,128u,spiral_tiles);
    set_bkg_data(128u,sizeof(spiral_tiles)/16u-128u,spiral_tiles+2048u);
    set_bkg_tiles(0u,0u,20u,14u,spiral_attr);
    fill_bkg_rect(0u,14u,20u,4u,5u);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,0u,20u,14u,spiral_map);
    gotoxy(1u,15u);printf("Creating galaxy...");
}
