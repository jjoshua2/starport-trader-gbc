/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 99
#include <gb/gb.h>
#include <gb/cgb.h>
#include "frontier_ui.h"
#include "../build/frontier_tiles.h"
void st_front_banner(uint8_t style,uint8_t rival) ST_GAME_BANKED {
    static const palette_color_t colors[][4]={
        {RGB(1,4,9),RGB(5,10,19),RGB(8,24,26),RGB(29,31,27)},
        {RGB(1,4,9),RGB(13,7,14),RGB(25,14,10),RGB(31,26,15)},
        {RGB(1,4,9),RGB(7,8,18),RGB(17,15,27),RGB(31,28,21)}
    };
    uint8_t i,tiles[60];
    if(style==3u)style+=rival;
    for(i=0;i<60u;i++)tiles[i]=i;
    set_bkg_palette(6u,1u,colors[style==1u || style==3u?1u:style==4u?2u:0u]);
    VBK_REG=VBK_ATTRIBUTES;set_bkg_data(0u,60u,strips+960u*style);
    fill_bkg_rect_attributes(0u,1u,20u,3u,14u);
    VBK_REG=VBK_TILES;set_bkg_tiles(0u,1u,20u,3u,tiles);
}

/* Art is page-local. The first sixty BG1 tiles hold the header. */
void st_front_lanes(uint8_t known,uint8_t closed) ST_GAME_BANKED {
    uint8_t i,tiles[80];
    uint8_t panel=known&F_BIT(F_DAWN)?5u:known&F_BIT(F_SPIRE)?3u:known&F_BIT(F_VALE)?1u:0u;
    if(panel && closed)++panel;
    for(i=0;i<80u;i++)tiles[i]=60u+i;
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(60u,80u,routes+1280u*panel);
    fill_bkg_rect_attributes(0u,4u,20u,4u,14u);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,4u,20u,4u,tiles);
}
