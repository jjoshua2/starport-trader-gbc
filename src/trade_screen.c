/* Controller market quantity limit, extracted from main.c.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef __SDCC
#ifdef ST_ACHIEVEMENT_REVIEW
/* Share the review cartridge's economy bank with bank_rules. */
#pragma bank 94
#else
#pragma bank 6
#endif
#endif
#include "trade_screen.h"
#include "bank_rules.h"

static uint8_t market_offer(const STGame *g,uint8_t good,uint8_t selling,
                             uint16_t *units,uint32_t *funds){
    uint16_t price,space;
    if(!g || good>=ST_GOODS)return ST_MARKET_NO_QUOTE;
    if(!selling && g->debt>ST_BANK_MAX_DEBT_FOR_TRAVEL)return ST_MARKET_DEBT;
    price=selling?g->sell_price[good]:st_game_port_buy_price(g,good);
    if(!price)return ST_MARKET_NO_QUOTE;
    if(selling){
        *units=g->cargo[good];
        return *units?ST_MARKET_READY:ST_MARKET_NOT_OWNED;
    }
    *units=g->galaxy.systems[g->current].stock[good];
    if(!*units)return ST_MARKET_NO_STOCK;
    space=st_game_market_buy_space(g);
    if(!space)return g->leave_empty && st_game_hold(g)<st_game_cargo_bays(g)?
        ST_MARKET_RESERVED:ST_MARKET_FULL;
    if(*units>space)*units=space;
    *funds=st_game_spendable(g);
    return *funds>=price?ST_MARKET_READY:ST_MARKET_NO_FUNDS;
}
uint8_t st_trade_screen_status(const STGame *g,uint8_t good,uint8_t selling) ST_GAME_BANKED {
    uint16_t units;
    uint32_t funds;
    return market_offer(g,good,selling,&units,&funds);
}
uint8_t st_trade_screen_max_quantity(const STGame *g,uint8_t good,uint8_t selling) ST_GAME_BANKED {
    uint16_t n,price;
    uint32_t funds;
    if(market_offer(g,good,selling,&n,&funds)!=ST_MARKET_READY)return 0u;
    if(!selling){
        price=st_game_port_buy_price(g,good);
        /* Avoid a 32-bit division when all selected units are affordable;
         * otherwise the quotient is already strictly below n. */
        if(funds<(uint32_t)n*price)n=(uint16_t)(funds/price);
    }
    return (uint8_t)(n>75u?75u:n);
}

void st_trade_sale_preview(const STGame *g,uint8_t good,uint16_t quantity,
    uint16_t price,uint32_t *basis,uint32_t *proceeds) ST_GAME_BANKED {
    uint16_t owned;
    *basis=*proceeds=0UL;
    if(!g || good>=ST_GOODS || !quantity || !price)return;
    owned=g->cargo[good];
    if(!owned)return;
    if(quantity>owned)quantity=owned;
    /* SellCargo and TradeInOrbit leave floor(basis * remaining / owned).
     * Subtract that exact remaining amount rather than rounding each unit. */
    *basis=g->cost_basis[good]-(g->cost_basis[good]*(owned-quantity))/owned;
    *proceeds=(uint32_t)quantity*price;
    if(*proceeds>ST_MAX_CREDITS-g->credits)*proceeds=ST_MAX_CREDITS-g->credits;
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
