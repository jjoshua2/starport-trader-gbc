/* Compact GBC star-map projection and reachable-route rules.
 * Layout graphics are original for Starport Trader; original planet coordinates
 * copyright Pieter Spronck (C) 2000-2005, GPL-2.0-or-later.
 */
#ifndef STARPORT_MAP_PROJECTION_H
#define STARPORT_MAP_PROJECTION_H
#include "game.h"
#ifdef __SDCC
#define ST_MAP_BANKED __banked
#else
#define ST_MAP_BANKED
#endif
#define ST_MAP_X0 1u
#define ST_MAP_Y0 4u
#define ST_MAP_COLUMNS 18u
#define ST_MAP_ROWS 9u
#define ST_MAP_REACHABLE_BYTES ((ST_SYSTEMS+7u)/8u)
uint8_t st_map_column(const STSystem *system);
uint8_t st_map_row(const STSystem *system);
uint8_t st_map_is_reachable(const STGame *game, uint8_t destination) ST_MAP_BANKED;
/* Fill a scratch bitset, LSB-first by world index, and return its population. */
uint8_t st_map_reachable_set(const STGame *game,uint8_t bits[ST_MAP_REACHABLE_BYTES]) ST_MAP_BANKED;
/* Optional known-data layers. Palette 5 is unknown/mixed; 1..4
 * correspond to paired levels, not profitability or safety ratings.
 * Reachability is the already-computed current chart bit, never a guess. */
enum { ST_MAP_VIEW_ROUTE, ST_MAP_VIEW_TECH, ST_MAP_VIEW_TRADE };
static inline uint8_t st_map_known_band(const STGame *g,uint8_t world,uint8_t reachable,uint8_t view){
    uint8_t v;
    if(!g || world>=ST_SYSTEMS || (view!=ST_MAP_VIEW_TECH && view!=ST_MAP_VIEW_TRADE))return 5u;
    if(world!=g->current && !reachable && !(g->visited[world>>3]&(1u<<(world&7u))))return 5u;
    if(view==ST_MAP_VIEW_TECH)v=g->galaxy.systems[world].market.tech;
    else {
        uint8_t p=g->galaxy.systems[world].market.politics;
        if(p>=ST_POLITICS)return 5u;
        v=st_politics[p].traders;
    }
    return v<8u?(uint8_t)(1u+(v>>1)):5u;
}
/* Destinations explicitly revealed by the existing quest log. */
#define ST_MAP_QUEST_MAX 9u
uint8_t st_map_quest_targets(const STGame *g,uint8_t worlds[ST_MAP_QUEST_MAX]) ST_MAP_BANKED;
uint8_t st_map_next_quest(const STGame *g,uint8_t previous,uint8_t forward) ST_MAP_BANKED;
/* Known pre-contact charges only: no RNG, repairs or encounter prediction. */
typedef struct {
    uint32_t required_cash,interest,cash_paid,debt_added;
    uint8_t status;
} STVoyagePreview;
void st_map_voyage_preview(const STGame *g,uint8_t target,uint8_t jump,STVoyagePreview *preview) ST_MAP_BANKED;
#endif
