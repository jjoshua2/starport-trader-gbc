/* Host-testable controller market quantity limit. SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef STARPORT_TRADE_SCREEN_H
#define STARPORT_TRADE_SCREEN_H
#include "game.h"

uint8_t st_trade_screen_max_quantity(const STGame *game,uint8_t good,uint8_t selling) ST_GAME_BANKED;
#endif
