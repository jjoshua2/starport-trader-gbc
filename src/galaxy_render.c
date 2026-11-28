/* Original four-color, 8x8 tile glyphs for the Game Boy Color star map.
 * Tile art copyright (C) 2026 Starport Trader contributors.
 * Released under GPL-2.0-or-later with the game.
 */
#ifdef __SDCC
#pragma bank 3
#endif
#include <gb/gb.h>
#include "galaxy_render.h"
#include "map_projection.h"
#define TILE_STAR_FAR 208u
#define TILE_STAR_REACHABLE 209u
#define TILE_STAR_TARGET 210u
#define TILE_STAR_HOME 211u
static const uint8_t map_tiles[64]={
    /* Dim 2x2 distant planet (palette index 1) */
    0,0, 0,0, 0,0, 0x18,0, 0x18,0, 0,0, 0,0, 0,0,
    /* Brighter reachable world, palette index 2 */
    0,0, 0,0, 0,0x18, 0,0x3c, 0,0x3c, 0,0x18, 0,0, 0,0,
    /* Selected target: hollow navigation ring (palette index 3) */
    0x18,0x18, 0x24,0x24, 0x42,0x42, 0x81,0x81,
    0x81,0x81, 0x42,0x42, 0x24,0x24, 0x18,0x18,
    /* Home ship: filled diamond (palette index 3) */
    0,0, 0x18,0x18, 0x3c,0x3c, 0x7e,0x7e,
    0x7e,0x7e, 0x3c,0x3c, 0x18,0x18, 0,0
};
static void mark(const STSystem *system,uint8_t tile){
    set_bkg_tile_xy(st_map_column(system),st_map_row(system),tile);
}
void st_draw_galaxy_map(const STGame *g,uint8_t selected) ST_RENDER_BANKED {
    uint8_t i;
    set_bkg_data(TILE_STAR_FAR,4u,map_tiles);
    /* Render distant stars first. Give reachable planets priority when
     * multiple systems fall in the same 8x8 coarse projection cell.
     */
    for(i=0;i<ST_SYSTEMS;i++){
        if(i==g->current || i==selected)continue;
        mark(&g->galaxy.systems[i],TILE_STAR_FAR);
    }
    for(i=0;i<ST_SYSTEMS;i++){
        if(i==g->current || i==selected)continue;
        if(st_map_is_reachable(g,i))
            mark(&g->galaxy.systems[i],TILE_STAR_REACHABLE);
    }
    mark(&g->galaxy.systems[g->current],TILE_STAR_HOME);
    if(selected<ST_SYSTEMS)mark(&g->galaxy.systems[selected],TILE_STAR_TARGET);
}
