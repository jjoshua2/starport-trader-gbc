/* Original port-authored art, separate bank from the personnel UI.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
/* Bank 27 fits the expanded portraits in both full and legacy ROMs.
 * Keep all identity tables and their readers in this same ROM bank. */
#pragma bank 27
#include <gb/gb.h>
#include <gb/cgb.h>
#include "personnel_art.h"
#include "personnel_tiles.h"
#include "personnel_identities.h"

static const palette_color_t personnel_inks[5][4]={
    {RGB(1,4,9),RGB(7,12,17),RGB(17,23,25),RGB(31,29,22)},
    {RGB(1,4,9),RGB(13,8,7),RGB(25,16,10),RGB(31,27,16)},
    {RGB(1,4,9),RGB(6,13,10),RGB(12,24,18),RGB(25,31,22)},
    {RGB(1,4,9),RGB(12,8,17),RGB(22,17,26),RGB(31,27,30)},
    {RGB(1,4,9),RGB(9,11,20),RGB(14,21,30),RGB(26,30,31)}
};
static const palette_color_t meter_ink[4]={RGB(1,4,9),RGB(8,12,18),RGB(11,24,25),RGB(25,31,28)};
/* Two pips per tile: unlit / first lit / both lit. Four-pixel high
 * indicator bars; the explicit printed skill is authoritative. */
static const uint8_t meter_tiles[48]={
    0,0,0,0,0x66,0,0x66,0,0x66,0,0x66,0,0,0,0,0,
    0,0,0,0,0x06,0x60,0x06,0x60,0x06,0x60,0x06,0x60,0,0,0,0,
    0,0,0,0,0,0x66,0,0x66,0,0x66,0,0x66,0,0,0,0
};
/* BG1: 0..24 archetype, 25..27 meter, 28..52 identity overlay,
 * 53..55 berth, 56..59 role. Never touch BG0 console patterns. */
static const uint8_t berth_tiles[48]={0x3c,0x3c,0x42,0x42,0x81,0x81,0x81,0x81,0x81,0x81,0x81,0x81,0x42,0x42,0x3c,0x3c,0x3c,0x3c,0x7e,0x7e,0xff,0xff,0xe7,0xe7,0xe7,0xe7,0xff,0xff,0x7e,0x7e,0x3c,0x3c,0x00,0x00,0x00,0x00,0x24,0x24,0x18,0x18,0x18,0x18,0x24,0x24,0x00,0x00,0x00,0x00};
static const uint8_t role_tiles[64]={0x18,0x18,0x18,0x18,0x3c,0x3c,0x7e,0x7e,0xdb,0xdb,0x18,0x18,0x24,0x24,0x42,0x42,0x81,0x81,0x42,0x42,0x24,0x24,0x18,0x18,0x18,0x18,0x24,0x24,0x42,0x42,0xc3,0xc3,0x7e,0x7e,0xc3,0xc3,0xbd,0xbd,0xa5,0xa5,0xa5,0xa5,0xbd,0xbd,0xc3,0xc3,0x7e,0x7e,0xc6,0xc6,0x86,0x86,0x4c,0x4c,0x38,0x38,0x18,0x18,0x34,0x34,0x62,0x62,0xc0,0xc0};
void st_personnel_draw_berths(uint8_t row,uint8_t used,uint8_t cap,uint8_t palette) __banked {
    uint8_t i;
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(53u,3u,berth_tiles);
    VBK_REG=VBK_TILES;
    for(i=0u;i<2u;i++){
        set_bkg_tile_xy(18u+i,row,i>=cap?55u:i<used?54u:53u);
        set_bkg_attribute_xy(18u+i,row,0x08u|palette);
    }
    VBK_REG=VBK_TILES;
}
void st_personnel_load_roles(void) __banked {
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(56u,4u,role_tiles);
    set_bkg_data(25u,3u,meter_tiles);
    VBK_REG=VBK_TILES;
}
void st_personnel_draw_portrait(uint8_t id) __banked {
    uint8_t n,index,count;
    if(id>30u)id=0u;
    n=id?(uint8_t)((id-1u)%6u):6u;
    index=id?id-1u:0u;
    count=id?personnel_identity_counts[index]:0u;
    set_bkg_palette(7u,1u,personnel_inks[id?(id-1u)/6u:0u]);
    set_bkg_palette(6u,1u,meter_ink);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,personnel_counts[n],personnel_patterns[n]);
    set_bkg_data(25u,3u,meter_tiles);
    if(count)set_bkg_data(28u,count,personnel_identity_patterns[index]);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(15u,10u,5u,5u,id?personnel_identity_maps[index]:personnel_maps[n]);
    fill_bkg_rect_attributes(15u,10u,5u,5u,0x0fu);
    VBK_REG=VBK_TILES;
}
