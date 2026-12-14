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
/* Linear zero-based chart cell, same clamping as row/column projection. */
uint8_t st_map_cell(const STSystem *system);
uint8_t st_map_next_target(const STGame *game,uint8_t previous,uint8_t forward) ST_MAP_BANKED;
uint8_t st_map_is_reachable(const STGame *game, uint8_t destination) ST_MAP_BANKED;
/* Fill a scratch bitset, LSB-first by world index, and return its population. */
uint8_t st_map_reachable_set(const STGame *game,uint8_t bits[ST_MAP_REACHABLE_BYTES]) ST_MAP_BANKED;
/* Public galactic-chart metadata: the Palm original displays technology
 * even for unvisited/out-of-range systems (WarpFormEvent.c DrawGalaxy).
 * No resource, current market event, stock, prices or quest data is read. */
enum { ST_MAP_VIEW_ROUTE, ST_MAP_VIEW_TECH, ST_MAP_VIEW_EXPLORE };
#define ST_MAP_TECH_MIXED 9u
static inline uint8_t st_map_tech_code(const STGame *g,uint8_t world){
    return g && world<ST_SYSTEMS && g->galaxy.systems[world].market.tech<ST_TECH_LEVELS?
        (uint8_t)(1u+g->galaxy.systems[world].market.tech):ST_MAP_TECH_MIXED;
}
/* Saved identities never depend on the order of visible quest cards or on
 * the current step of a multi-port mission. Do not renumber these values. */
enum { ST_QUEST_PIN_NONE=0, ST_QUEST_PIN_MOON=1, ST_QUEST_PIN_MEDICINE=2,
       ST_QUEST_PIN_JAREK=3, ST_QUEST_PIN_INVASION=4, ST_QUEST_PIN_WILD=5,
       ST_QUEST_PIN_REACTOR=6, ST_QUEST_PIN_MONSTER=7, ST_QUEST_PIN_DRAGONFLY=8,
       ST_QUEST_PIN_EXPERIMENT=9, ST_QUEST_PIN_SURVEY=10, ST_QUEST_PIN_FRONTIER=11 };
/* Destinations explicitly revealed by the existing quest log. */
#ifdef ST_ACHIEVEMENT_REVIEW
#define ST_MAP_QUEST_MAX 11u /* original campaign, survey and Frontier */
#else
#define ST_MAP_QUEST_MAX 9u
#endif
/* Changes live in the career and are flushed by the next normal checkpoint. */
void st_map_pin(STGame *g,uint8_t world,uint8_t prefer_legacy) ST_MAP_BANKED;
uint8_t st_map_pinned_world(const STGame *g) ST_MAP_BANKED;
/* Pass a world array to list/deduplicate known targets; NULL only asks
 * whether any public target exists, without allocating a list. */
uint8_t st_map_quest_targets(const STGame *g,uint8_t worlds[ST_MAP_QUEST_MAX]) ST_MAP_BANKED;
uint8_t st_map_next_quest(const STGame *g,uint8_t previous,uint8_t forward) ST_MAP_BANKED;
/* Known pre-contact charges only: no RNG, repairs or encounter prediction. */
typedef struct {
    uint32_t required_cash,interest,cash_paid,debt_added;
    uint8_t status;
} STVoyagePreview;
void st_map_voyage_preview(const STGame *g,uint8_t target,uint8_t jump,STVoyagePreview *preview) ST_MAP_BANKED;
#endif
