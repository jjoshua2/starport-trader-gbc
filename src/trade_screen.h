/* Host-testable controller market quantity limit. SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef STARPORT_TRADE_SCREEN_H
#define STARPORT_TRADE_SCREEN_H
#include "game.h"

uint8_t st_trade_screen_max_quantity(const STGame *game,uint8_t good,uint8_t selling) ST_GAME_BANKED;
/* Paid disposal at a port is independent of whether it buys the good. */
uint16_t st_game_dump_limit(const STGame *g,uint8_t good) ST_GAME_BANKED;
uint8_t st_game_dump(STGame *g,uint8_t good,uint16_t amount) ST_GAME_BANKED;
/* StandardPrice only, no market RNG, disruption or unvisited resource. */
uint16_t st_game_average_price(const STGame *g,uint8_t target,uint8_t good) ST_GAME_BANKED;
#endif
