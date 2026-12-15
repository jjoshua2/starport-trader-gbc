/* Native career plates reuse bank 16's retired compact offer space.
 * Partial-art comparison builds still need that bank for the small set.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifdef ST_ALL_QUEST_ART
#pragma bank 16
#else
#pragma bank 100
#endif
#include <gb/gb.h>
#include <gb/cgb.h>
#include "frontier_ui.h"
#include "cinematic.h"
#define ST_FRONT_GALLERY
#include "../build/frontier_tiles.h"

/* The plate owns BG1 tiles 0..119 at most, beneath the heading. Palette
 * zero supplies the cool ink. The selected accent occupies palette six. */
void st_front_gallery(uint8_t plate) ST_GAME_BANKED {
    static const palette_color_t colors[][4]={
        {RGB(1,4,9),RGB(13,6,15),RGB(29,13,11),RGB(31,28,17)},
        {RGB(1,4,9),RGB(8,7,20),RGB(14,18,31),RGB(27,31,31)},
        {RGB(1,4,9),RGB(3,11,15),RGB(4,24,24),RGB(29,31,23)},
        {RGB(1,4,9),RGB(14,5,11),RGB(30,11,12),RGB(31,29,24)},
        {RGB(1,4,9),RGB(9,6,18),RGB(21,11,26),RGB(31,24,29)}
    };
    static const uint8_t accent[]={0,1,2,3,4,1,0,3};
    uint16_t start=offset[plate];
    uint8_t count=offset[plate+1u]-start,i,tiles[120];
    for(i=0u;i<count;++i)tiles[i]=i;
    set_bkg_palette(6u,1u,colors[accent[plate]]);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,count,art+16u*start);
    set_bkg_tiles(0u,1u,20u,count/20u,attributes+start);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,1u,20u,count/20u,tiles);
    st_cinematic_detail(ST_DETAIL_COURIER);
}
