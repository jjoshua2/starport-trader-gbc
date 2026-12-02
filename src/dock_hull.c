/* Larger owned-hull berth artwork. No runtime scaling or save state.
 * GPL-2.0-or-later. */
#pragma bank 19
#include <gb/gb.h>
#include <gb/cgb.h>
#include "ship_catalog.h"
#include "dock_hull.h"
#define HANGAR_HULLS ST_BUYABLE_SHIPS
#include "dock_hull_tiles.h"
#include "dock_nameplate_tiles.h"
/* Display-only condition bands. Every missing hull point is visible;
 * no division or percentage rounding can hide light damage. */
void st_upload_dock_hull(uint8_t ship_type,uint16_t hull,uint16_t maximum) __banked {
    uint8_t state;
    if(ship_type>=ST_BUYABLE_SHIPS)return;
    state=hull>=maximum?0u:hull>maximum/2u?1u:hull>maximum/4u?2u:3u;
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(224u,ST_DOCK_HULL_COUNT,dock_hull_patterns[ship_type][state]);
    set_bkg_data(242u,ST_DOCK_NAMEPLATE_COUNT,dock_nameplate_patterns[ship_type]);
    VBK_REG=VBK_TILES;
}
