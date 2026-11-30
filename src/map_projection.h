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
/* Optional known-data layers. Tech codes 1..4 pair levels, 5 unknown.
 * Combined codes 1..15 are five illustrative government families times
 * three technology bands; 16 unknown/mixed. No rating of profitability,
 * danger, political merit, or hidden information. Exact government names
 * remain in the existing warp confirmation.
 */
enum { ST_MAP_VIEW_ROUTE, ST_MAP_VIEW_TECH, ST_MAP_VIEW_GOV };
#define ST_MAP_GOV_UNKNOWN 16u
static inline uint8_t st_map_government_family(uint8_t p){
    /* Original table index order. Mkt: Capitalist/Corporate;
     * St: Communist/Dictatorship/Fascist/Military/Socialist;
     * Trad: Feudal/Monarchy/Theocracy; Tech: Cybernetic/Technocracy;
     * Oth: Anarchy/Confederacy/Democracy/Pacifist/Satori.
     * These are display groupings, not gameplay categories. */
    static const uint8_t families[ST_POLITICS]={5,1,2,5,1,4,5,2,2,3,2,3,5,2,5,4,3};
    return p<ST_POLITICS?families[p]:0u;
}
static inline uint8_t st_map_known_band(const STGame *g,uint8_t world,uint8_t reachable,uint8_t view){
    uint8_t unknown=view==ST_MAP_VIEW_GOV?ST_MAP_GOV_UNKNOWN:5u,tech,family;
    if(!g || world>=ST_SYSTEMS || (view!=ST_MAP_VIEW_TECH && view!=ST_MAP_VIEW_GOV))return unknown;
    if(world!=g->current && !reachable && !(g->visited[world>>3]&(1u<<(world&7u))))return unknown;
    tech=g->galaxy.systems[world].market.tech;
    if(tech>=ST_TECH_LEVELS)return unknown;
    if(view==ST_MAP_VIEW_TECH)return (uint8_t)(1u+(tech>>1));
    family=st_map_government_family(g->galaxy.systems[world].market.politics);
    return family?(uint8_t)(3u*(family-1u)+1u+(tech>=6u?2u:tech>=3u?1u:0u)):unknown;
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
