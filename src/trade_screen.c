/* Controller market quantity limit, extracted from main.c.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef __SDCC
#pragma bank 6
#endif
#include "trade_screen.h"
#include "bank_rules.h"

uint8_t st_trade_screen_max_quantity(const STGame *g,uint8_t good,uint8_t selling) ST_GAME_BANKED {
    uint16_t price,n,used,capacity;
    if(!g || good>=ST_GOODS)return 0u;
    price=selling ? g->sell_price[good] : g->buy_price[good];
    if(!price)return 0u;
    if(selling){
        n=g->cargo[good];
    }else{
        if(g->debt>ST_BANK_MAX_DEBT_FOR_TRAVEL)return 0u;
        capacity=st_game_cargo_bays(g);
        used=st_game_hold(g);
        if(used>=capacity)return 0u;
        n=g->galaxy.systems[g->current].stock[good];
        if(n>capacity-used)n=capacity-used;
        /* Never narrow a large credits/price quotient before clamping. */
        if(n>st_game_spendable(g)/price)n=(uint16_t)(st_game_spendable(g)/price);
    }
    return (uint8_t)(n>75u?75u:n);
}

/* Palm Cargo.c's quantity dialog reserves the next voyage's service costs
 * and charges 5*(difficulty+1) credits per unit. Match that affordability
 * formula, rather than the inconsistent multiplication in SellCargo. */
uint16_t st_game_dump_limit(const STGame *g,uint8_t good) ST_GAME_BANKED {
    uint32_t available;
    if(!g || g->game_over || g->encounter.active || good>=ST_GOODS || !g->cargo[good])return 0u;
    available=st_game_spendable(g)/(5u*(g->difficulty+1u));
    return available<g->cargo[good] ? (uint16_t)available : g->cargo[good];
}
uint8_t st_game_dump(STGame *g,uint8_t good,uint16_t amount) ST_GAME_BANKED {
    uint16_t limit,old;
    if(!g || g->game_over || g->encounter.active || good>=ST_GOODS || !amount || !g->cargo[good])
        return ST_TRADE_NONE;
    limit=st_game_dump_limit(g,good);
    if(!limit)return ST_TRADE_NO_FUNDS;
    if(amount>limit)amount=limit;
    old=g->cargo[good];
    g->cost_basis[good]=g->cost_basis[good]*(old-amount)/old;
    g->cargo[good]-=amount;
    g->credits-=(uint32_t)amount*5u*(g->difficulty+1u);
    return ST_TRADE_OK;
}

/* Palm Traveler.c ShowAveragePrices: an estimate, NOT a future quote. */
uint16_t st_game_average_price(const STGame *g,uint8_t target,uint8_t good) ST_GAME_BANKED {
    STWorldMarket market;
    if(!g || target>=ST_SYSTEMS || good>=ST_GOODS)return 0u;
    market=g->galaxy.systems[target].market;
    if(!st_game_visited(g,target))market.resource=0u;
    return (uint16_t)st_standard_price(good,market);
}
