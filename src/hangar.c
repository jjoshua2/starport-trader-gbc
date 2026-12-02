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

#define PORTRAIT_X 12u
#define PORTRAIT_Y 4u
#define PORTRAIT_PALETTE 7u
#define PORTRAIT_ATTR (0x08u | PORTRAIT_PALETTE)

typedef char hangar_matches_catalog[(HANGAR_HULLS == ST_BUYABLE_SHIPS) ? 1 : -1];
typedef char hangar_matches_flight[(HANGAR_FLIGHT_TILES == ST_FLIGHT_SHIP_TILES) ? 1 : -1];

static const uint8_t portrait_map[HANGAR_TILES] = {
     0u,  1u,  2u,  3u,  4u,  5u,  6u,  7u,
     8u,  9u, 10u, 11u, 12u, 13u, 14u, 15u,
    16u, 17u, 18u, 19u, 20u, 21u, 22u, 23u,
    24u, 25u, 26u, 27u, 28u, 29u, 30u, 31u,
    32u, 33u, 34u, 35u, 36u, 37u, 38u, 39u,
    40u, 41u, 42u, 43u, 44u, 45u, 46u, 47u,
    48u, 49u, 50u, 51u, 52u, 53u, 54u, 55u
};
static uint8_t portrait_active;

void st_clear_ship_portrait(void) __banked {
    if (!portrait_active) return;
    fill_bkg_rect_attributes(PORTRAIT_X, PORTRAIT_Y, HANGAR_WIDTH, HANGAR_HEIGHT, 0);
    portrait_active = 0;
}

void st_draw_ship_portrait(uint8_t ship_type) __banked {
    if (ship_type >= HANGAR_HULLS) return;
    set_bkg_palette(PORTRAIT_PALETTE, 1, hangar_palettes[ship_type]);
    VBK_REG = VBK_ATTRIBUTES;
    set_bkg_data(0, HANGAR_TILES, hangar_patterns[ship_type]);
    VBK_REG = VBK_TILES;
    set_bkg_tiles(PORTRAIT_X, PORTRAIT_Y, HANGAR_WIDTH, HANGAR_HEIGHT, portrait_map);
    fill_bkg_rect_attributes(PORTRAIT_X, PORTRAIT_Y, HANGAR_WIDTH, HANGAR_HEIGHT, PORTRAIT_ATTR);
    portrait_active = 1;
}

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
