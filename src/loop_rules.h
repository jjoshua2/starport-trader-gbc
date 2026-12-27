/* Public-chart routing and local transaction quotes. SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_LOOP_RULES_H
#define ST_LOOP_RULES_H
#include "game.h"
/* Previously unused. Zero means full-stack quotes and full arrivals. */
#define ST_LOOP_OPTIONS 4u
#define ST_LOOP_SHORT 1u
#define ST_LOOP_SINGLE 2u
typedef struct {
    uint32_t basis,proceeds;
    uint16_t units,kept;
    uint8_t stacks,losses,capped;
} STBulkQuote;
typedef struct {
    uint32_t refund,cost,cash;
    uint8_t old,fuel;
} STSwapQuote;
void st_bulk_quote(const STGame *g,STBulkQuote *q) ST_GAME_BANKED;
uint8_t st_bulk_commit(STGame *g) ST_GAME_BANKED;
uint8_t st_exchange(STGame *g,uint8_t cat,uint8_t slot,uint8_t item,STSwapQuote *q,uint8_t accept) ST_GAME_BANKED;
uint8_t st_quest_hop(const STGame *g,uint8_t goal) ST_GAME_BANKED;
#endif
