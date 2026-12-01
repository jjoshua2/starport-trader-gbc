/* Original losslessly packed GBC showroom art. GPL-2.0-or-later. */
#pragma bank 11
#include <gb/gb.h>
#include <gb/cgb.h>
#include "ship_showcase.h"
#include "showcase_tiles_2.h"
#include "showcase_unpack.h"
void st_showcase_art_2(uint8_t hull) __banked {
    uint8_t i=hull-7u;
    set_bkg_palette(6u,1u,showroom_room);
    set_bkg_palette(7u,1u,showroom_hull[i]);
    showroom_upload(showroom_art[i],showroom_attrs[i],showroom_maps[i],showroom_counts[i]);
}
