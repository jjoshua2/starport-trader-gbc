/* Larger owned-hull berth artwork. No runtime scaling or save state.
 * GPL-2.0-or-later. */
#pragma bank 30
#include <gb/gb.h>
#include <gb/cgb.h>
#include "ship_catalog.h"
#include "dock_hull.h"
#define HANGAR_HULLS ST_BUYABLE_SHIPS
#include "dock_hull_tiles.h"
void st_upload_dock_hull(uint8_t ship_type) __banked {
    if(ship_type>=ST_BUYABLE_SHIPS)return;
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(224u,ST_DOCK_HULL_COUNT,dock_hull_patterns[ship_type]);
    VBK_REG=VBK_TILES;
}
