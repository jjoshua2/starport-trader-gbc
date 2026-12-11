/* Host-testable controller market quantity limit. SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef STARPORT_TRADE_SCREEN_H
#define STARPORT_TRADE_SCREEN_H
#include "game.h"

/* Read-only reasons share the same availability check as the quantity picker. */
enum { ST_MARKET_READY, ST_MARKET_NO_QUOTE, ST_MARKET_NOT_OWNED,
       ST_MARKET_NO_STOCK, ST_MARKET_DEBT, ST_MARKET_FULL,
       ST_MARKET_RESERVED, ST_MARKET_NO_FUNDS };
/* A local, visible event association, not a quote or profitability
 * comparison. Unquoted/illegal goods do not receive an event marker. */
static inline uint8_t st_trade_local_event(const STGame *g,uint8_t good,uint8_t selling){
    uint8_t status;
    if(!g || g->current>=ST_SYSTEMS || good>=ST_GOODS)return 0u;
    status=g->galaxy.systems[g->current].market.status;
    return status && status<8u && st_goods[good].double_price_status==(int8_t)status &&
        (selling?g->sell_price[good]:st_game_port_buy_price(g,good)) ? status:0u;
}
uint8_t st_trade_screen_status(const STGame *game,uint8_t good,uint8_t selling) ST_GAME_BANKED;
uint8_t st_trade_screen_max_quantity(const STGame *game,uint8_t good,uint8_t selling) ST_GAME_BANKED;
/* Actual allocated historical cost and credited proceeds for a proposed sale.
 * No mutation, no random draws, no prediction of another world's quote. */
void st_trade_sale_preview(const STGame *g,uint8_t good,uint16_t quantity,
    uint16_t price,uint32_t *basis,uint32_t *proceeds) ST_GAME_BANKED;
/* Paid disposal at a port is independent of whether it buys the good. */
uint16_t st_game_dump_limit(const STGame *g,uint8_t good) ST_GAME_BANKED;
uint8_t st_game_dump(STGame *g,uint8_t good,uint16_t amount) ST_GAME_BANKED;
/* StandardPrice only, no market RNG, disruption or unvisited resource. */
uint16_t st_game_average_price(const STGame *g,uint8_t target,uint8_t good) ST_GAME_BANKED;
#endif
