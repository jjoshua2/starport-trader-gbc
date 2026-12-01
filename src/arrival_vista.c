/* Original cosmetic arrival environments; GPL-2.0-or-later. */
#pragma bank 24
#include <gb/gb.h>
#include <gb/cgb.h>
#include "arrival_vista.h"
#include "arrival_vista_tiles.h"
#define SPACE RGB(2,4,10)
static const palette_color_t vista_inks[3][5][4]={
    {
        {SPACE,RGB(5,10,20),RGB(13,20,28),RGB(26,28,31)},
        {SPACE,RGB(13,10,22),RGB(25,18,10),RGB(31,28,18)},
        {SPACE,RGB(13,7,5),RGB(23,15,8),RGB(31,25,15)},
        {SPACE,RGB(9,5,4),RGB(19,11,7),RGB(28,18,12)},
        {SPACE,RGB(6,9,18),RGB(11,18,24),RGB(28,22,13)}
    },{
        {SPACE,RGB(5,10,20),RGB(13,20,28),RGB(26,28,31)},
        {SPACE,RGB(13,10,22),RGB(25,18,10),RGB(31,28,18)},
        {SPACE,RGB(4,12,18),RGB(8,22,25),RGB(24,30,31)},
        {SPACE,RGB(3,10,16),RGB(5,20,23),RGB(18,29,28)},
        {SPACE,RGB(6,9,18),RGB(11,18,24),RGB(28,22,13)}
    },{
        {SPACE,RGB(5,10,20),RGB(13,20,28),RGB(26,28,31)},
        {SPACE,RGB(13,10,22),RGB(25,18,10),RGB(31,28,18)},
        {SPACE,RGB(10,8,19),RGB(16,14,26),RGB(25,21,31)},
        {SPACE,RGB(8,10,17),RGB(15,18,25),RGB(31,24,13)},
        {SPACE,RGB(6,9,18),RGB(11,18,24),RGB(28,22,13)}
    }
};
void st_draw_arrival_vista(uint8_t kind) __banked {
    if(kind>=3u)kind=0u;
    /* A pure cosmetic world-index variant. No geography, market data or
     * gameplay RNG is consulted. Art uses BG bank 1 below tile 224. */
    set_bkg_palette(1u,5u,vista_inks[kind][0]);
    set_bkg_tiles(0u,0u,20u,14u,vista_maps[kind]);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,vista_counts[kind],vista_patterns[kind]);
    set_bkg_tiles(0u,0u,20u,14u,vista_attrs[kind]);
    VBK_REG=VBK_TILES;
}
