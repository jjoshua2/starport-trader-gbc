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
