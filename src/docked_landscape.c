/* Persistent original native port landscapes. GPL-2.0-or-later. */
#pragma bank 28
#include <gb/gb.h>
#include <gb/cgb.h>
#include "docked_landscape.h"
#include "docked_landscape_tiles.h"
#define SPACE RGB(1,4,9)
static const palette_color_t dock_inks[8][4]={
    {SPACE,RGB(9,5,6),RGB(19,12,9),RGB(31,25,15)},
    {SPACE,RGB(5,11,8),RGB(13,21,12),RGB(27,30,17)},
    {SPACE,RGB(8,10,16),RGB(16,19,22),RGB(29,29,26)},
    {SPACE,RGB(12,8,7),RGB(21,16,13),RGB(31,28,19)},
    {SPACE,RGB(10,7,10),RGB(19,13,15),RGB(30,24,16)},
    {SPACE,RGB(7,10,15),RGB(16,19,23),RGB(31,25,14)},
    {SPACE,RGB(5,10,15),RGB(11,21,23),RGB(22,31,28)},
    {SPACE,RGB(8,7,19),RGB(13,20,29),RGB(26,30,31)}
};
/* Same public government grouping as the approach-vista design. */
static const uint8_t government_accent[17]={0,1,0,0,1,4,0,3,3,2,3,2,0,0,0,4,2};
void st_draw_docked_landscape(uint8_t tech,uint8_t politics,uint8_t row) __banked {
    uint8_t accent=politics<17u?government_accent[politics]:0u;
    if(tech>=8u)tech=0u;
    set_bkg_palette(7u,1u,dock_inks[tech]);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(ST_DOCK_LANDSCAPE_TILE,ST_DOCK_LANDSCAPE_COUNT,dock_scenery[tech]);
    if(accent)set_bkg_data(ST_DOCK_PLAQUE_TILE,1u,dock_plaques[tech*5u+accent]);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(15u,row,5u,6u,dock_map);
    fill_bkg_rect_attributes(15u,row,5u,6u,15u);
    VBK_REG=VBK_TILES;
}
