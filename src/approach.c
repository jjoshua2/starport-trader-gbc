/* Fixed illustrated dividers in BG bank 1. GPL-2.0-or-later. */
#pragma bank 28
#include <gb/gb.h>
#include <gb/cgb.h>
#include "approach.h"
#include "sunset_tiles.h"
static const palette_color_t amber[]={RGB(1,4,9),RGB(12,8,16),RGB(31,14,9),RGB(31,27,14)};
void st_sunset(uint8_t row) __banked {
    set_bkg_palette(6u,1u,amber);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(10u,sizeof(sunset_tiles)/16u,sunset_tiles);
    set_bkg_tiles(0u,row,20u,4u,sunset_attr);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,row,20u,4u,sunset_map);
}

/* Twenty 2-pixel cells, one per 5% of maximum hull. The printed
 * threshold is authoritative. This is never a prediction of damage. */
void st_hull_mark(uint8_t percent) __banked {
    static const uint8_t patterns[]={
        0,0,0,0,0xaa,0,0xaa,0,0xaa,0,0xaa,0,0,0,0,0,
        0,0,0,0,0xaa,0x80,0xaa,0x80,0xaa,0x80,0xaa,0x80,0,0,0,0,
        0,0,0,0,0xaa,0xa0,0xaa,0xa0,0xaa,0xa0,0xaa,0xa0,0,0,0,0,
        0,0,0,0,0xaa,0xa8,0xaa,0xa8,0xaa,0xa8,0xaa,0xa8,0,0,0,0,
        0,0,0,0,0xaa,0xaa,0xaa,0xaa,0xaa,0xaa,0xaa,0xaa,0,0,0,0
    };
    uint8_t cells=percent/5u,i,bar[5];
    for(i=0u;i<5u;i++){
        bar[i]=32u+(cells>=4u?4u:cells);
        cells=cells>=4u?cells-4u:0u;
    }
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(32u,5u,patterns);
    fill_bkg_rect(15u,6u,5u,1u,12u);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(15u,6u,5u,1u,bar);
}
