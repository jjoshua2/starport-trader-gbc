/* Original GBC showroom art. GPL-2.0-or-later. */
#pragma bank 13
#include <gb/gb.h>
#include <gb/cgb.h>
#include "ship_showcase.h"
#include "showcase_tiles_3.h"
void st_showcase_art_3(uint8_t hull) __banked {
    uint8_t i=0u;
    (void)hull;
    set_bkg_palette(6u,1u,showroom_room);
    set_bkg_palette(7u,1u,showroom_hull[i]);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,showroom_counts[i],showroom_art[i]);
    set_bkg_tiles(1u,2u,18u,8u,showroom_attrs[i]);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(1u,2u,18u,8u,showroom_maps[i]);
}
