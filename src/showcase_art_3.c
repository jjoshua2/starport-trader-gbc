/* Original losslessly packed GBC showroom art. GPL-2.0-or-later. */
#pragma bank 10
#include <gb/gb.h>
#include <gb/cgb.h>
#include "ship_showcase.h"
#include "showcase_tiles_3.h"
#include "showcase_unpack.h"
void st_showcase_art_3(uint8_t hull) __banked {
    uint8_t i=0u;
    (void)hull;
    set_bkg_palette(6u,1u,showroom_room);
    set_bkg_palette(7u,1u,showroom_hull[i]);
    showroom_upload(showroom_art[i],showroom_attrs[i],showroom_maps[i],showroom_counts[i]);
}
