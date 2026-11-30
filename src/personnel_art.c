/* Original port-authored art, separate bank from the personnel UI.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 12
#include <gb/gb.h>
#include <gb/cgb.h>
#include "personnel_art.h"
#include "personnel_tiles.h"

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
void st_personnel_draw_portrait(uint8_t id) __banked {
    uint8_t n=id?(uint8_t)((id-1u)%6u):6u;
    set_bkg_palette(7u,1u,personnel_inks[id?(id-1u)/6u:0u]);
    set_bkg_palette(6u,1u,meter_ink);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,personnel_counts[n],personnel_patterns[n]);
    set_bkg_data(25u,3u,meter_tiles);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(15u,10u,5u,5u,personnel_maps[n]);
    fill_bkg_rect_attributes(15u,10u,5u,5u,0x0fu);
    VBK_REG=VBK_TILES;
}
