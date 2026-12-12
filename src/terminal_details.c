/* BG0 terminal accents. Never disturb resident port scenery in BG1.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 23
#include <gb/gb.h>
#include <gb/cgb.h>
#include "port_ui.h"
#include "terminal_trim.h"
#include "ui_colors.h"

static const palette_color_t warning[4]={
    RGB(10,3,6), RGB(15,6,10), RGB(27,11,9), RGB(31,27,18)
};
void st_terminal_details(uint8_t stocked,uint8_t urgent,uint8_t notices) __banked {
    uint8_t bars[5],i;
    VBK_REG=VBK_TILES;
    if(!urgent){
        set_bkg_data(210u,sizeof(planet_tiles)/16u,planet_tiles);
        set_bkg_tiles(15u,0u,5u,2u,planet_map);
        fill_bkg_rect_attributes(15u,0u,5u,2u,7u);
        VBK_REG=VBK_TILES;
    }
    set_bkg_data(220u,sizeof(stock_tiles)/16u,stock_tiles);
    set_bkg_tile_xy(11u,3u,stock_map[0]);
    for(i=0u;i!=5u;i++){
        bars[i]=stock_map[1u+(stocked>1u?2u:stocked)];
        stocked=stocked>1u?stocked-2u:0u;
    }
    set_bkg_tiles(13u,3u,5u,1u,bars);
    /* The illustration yields both rows as soon as any warning appears. */
    if(!notices){
        set_bkg_data(224u,sizeof(skyline_tiles)/16u,skyline_tiles);
        set_bkg_tiles(0u,13u,20u,2u,skyline_map);
        fill_bkg_rect_attributes(0u,13u,20u,2u,2u);
        VBK_REG=VBK_TILES;
    }
    set_bkg_palette(ST_UI_DANGER,1u,warning);
}
