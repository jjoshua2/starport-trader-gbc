/* Original Starport Trader ship portraits.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 10

#include <gb/gb.h>
#include <gb/cgb.h>
#include "hangar.h"
#include "ship_catalog.h"
#include "hangar_tiles.h"
#include "docked_landscape.h"
#include "hub_landscape.h"
#include "dock_hull.h"

typedef char hangar_matches_catalog[(HANGAR_HULLS == ST_BUYABLE_SHIPS) ? 1 : -1];
typedef char hangar_matches_flight[(HANGAR_FLIGHT_TILES == ST_FLIGHT_SHIP_TILES) ? 1 : -1];

void st_upload_ship_sprite(uint8_t ship_type, uint8_t tile, uint8_t palette) __banked {
    /* Preserve the established player sprite for the starting hull. */
    if (ship_type == ST_SHIP_GNAT || ship_type >= HANGAR_HULLS) return;
    set_sprite_palette(palette, 1, hangar_palettes[ship_type]);
    VBK_REG = VBK_ATTRIBUTES;
    set_sprite_data(tile, HANGAR_FLIGHT_TILES, hangar_flight_patterns[ship_type]);
    VBK_REG = VBK_TILES;
}

void st_upload_enemy_sprite(uint8_t ship_type,uint8_t tile) __banked {
    if(ship_type>=HANGAR_HULLS)return;
    VBK_REG=VBK_ATTRIBUTES;
    set_sprite_data(tile,HANGAR_FLIGHT_TILES,hangar_flight_patterns[ship_type]);
    VBK_REG=VBK_TILES;
}

/* Persistent local landscape, with the actual owned hull in the shared
 * center berth. No cinematic or input delay. The scenery module owns
 * palette 7, so the hull is lit by the local environment. */
void st_draw_dock_view(const STGame *game,uint8_t row) __banked {
    const STWorldMarket *market=&game->galaxy.systems[game->current].market;
    uint8_t ship_type=game->ship_type;
    if(ship_type>=HANGAR_HULLS)return;
    if(row==7u)st_draw_hub_landscape(market->tech,market->politics);
    else st_draw_docked_landscape(market->tech,market->politics,row);
    if(row==7u && ST_HUB_FULL_SCENE(market->tech)){
        st_upload_dock_hull(ship_type,game->hull,st_game_hull_max(game));
        return;
    }
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(91u,HANGAR_FLIGHT_TILES,hangar_flight_patterns[ship_type]);
    VBK_REG=VBK_TILES;
}
