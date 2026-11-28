/* Starport Trader Gnat trading, fuel and warp gameplay slice.
 * Space Trader original: Pieter Spronck (C) 2000-2005, GPL-2.0-or-later.
 * Port diverges until full ship/skill/quest/pirate systems have been added.
 */
#include "game.h"
#include <string.h>

uint16_t st_game_hold(const STGame *g){
    uint8_t i;
    uint16_t used=0;
    for(i=0;i<ST_GOODS;i++)used+=g->cargo[i];
    return used;
}
void st_game_quotes(STGame *g){
    uint8_t i;
    STWorldMarket market=g->galaxy.systems[g->current].market;
    for(i=0;i<ST_GOODS;i++){
        int32_t raw=st_standard_price(i,market),price;
        if(raw<=0){g->buy_price[i]=0;g->sell_price[i]=0;continue;}
        price=st_price_after_event(i,market,
              st_random(&g->galaxy,(uint16_t)st_goods[i].variance),
              st_random(&g->galaxy,(uint16_t)st_goods[i].variance));
        /* Port of original RecalculateBuyPrices: sellers receive the raw
         * quote (minus the criminal penalty), while purchasing costs
         * 1..12% more depending on the trader skill and production tech.
         */
        {
            int32_t sell=st_sell_price(price,g->police_score < -5);
            int32_t buy=g->police_score < -5 ? (sell*100L)/90L : sell;
            g->sell_price[i]=(uint16_t)sell;
            if(market.tech<st_goods[i].tech_production ||
               (i==ST_GOOD_CRYSTALS && !st_politics[market.politics].crystals_ok) ||
               (i==ST_GOOD_BLASTERS && !st_politics[market.politics].blasters_ok)){
                g->buy_price[i]=0;
            }else{
                buy=(buy*(int32_t)(113u-g->trader_skill))/100L;
                if(buy<=sell)buy=sell+1L;
                g->buy_price[i]=(uint16_t)buy;
            }
        }
    }
}
uint8_t st_game_new(STGame *g,uint32_t seed,uint8_t difficulty){
    uint8_t start;
    if(!g || difficulty>=ST_DIFFICULTIES)return 0;
    memset(g,0,sizeof(*g));
    if(!st_generate_galaxy(&g->galaxy,seed,difficulty))return 0;
    start=st_find_start(&g->galaxy);
    if(start>=ST_SYSTEMS)return 0;
    g->current=start;g->credits=1000UL;
    g->ship_type=ST_SHIP_GNAT;
    g->trader_skill=(difficulty<2u?4u:(difficulty==4u?2u:3u));
    g->fuel=st_game_fuel_tanks(g);
    g->hull=st_shiptypes[g->ship_type].hull_strength;
    {uint8_t k;
     for(k=0;k<ST_SLOTS;k++){
        g->weapon[k]=-1;g->shield[k]=-1;g->gadget[k]=-1;
     }
     g->weapon[0]=0; /* original starting Gnat has Pulse Laser */
    }
    g->difficulty=difficulty;
    st_game_quotes(g);
    return 1;
}
uint8_t st_game_buy(STGame *g,uint8_t good,uint16_t amount){
    STSystem *sys;
    uint16_t space,avail,qty,price;
    if(good>=ST_GOODS || !amount)return ST_TRADE_NONE;
    sys=&g->galaxy.systems[g->current];price=g->buy_price[good];
    if(!price || !sys->stock[good])return ST_TRADE_NONE;
    space=(uint16_t)(st_game_cargo_bays(g)-st_game_hold(g));
    if(!space)return ST_TRADE_NO_SPACE;
    if(g->credits<(uint32_t)price)return ST_TRADE_NO_FUNDS;
    avail=sys->stock[good];
    qty=amount;
    if(qty>avail)qty=avail;
    if(qty>space)qty=space;
    /* Never narrow the huge-credit quotient to 16 bits before clamping. */
    if(g->credits/price < qty)qty=(uint16_t)(g->credits/price);
    if(!qty)return ST_TRADE_NO_FUNDS;
    g->credits-=(uint32_t)qty*price;
    g->cost_basis[good]+=(uint32_t)qty*price;
    g->cargo[good]+=qty;
    sys->stock[good]-=qty;
    return ST_TRADE_OK;
}
uint8_t st_game_sell(STGame *g,uint8_t good,uint16_t amount){
    uint16_t qty,price,old;
    if(good>=ST_GOODS || !amount)return ST_TRADE_NONE;
    price=g->sell_price[good];old=g->cargo[good];
    if(!price || !old)return ST_TRADE_NONE;
    qty=amount;
    if(qty>old)qty=old;
    g->cost_basis[good]=(g->cost_basis[good]*(old-qty))/old;
    g->cargo[good]-=qty;
    g->credits+=(uint32_t)qty*price;
    if(g->credits>ST_MAX_CREDITS)g->credits=ST_MAX_CREDITS;
    /* Original SellCargo does not immediately return goods to local stock. */
    return ST_TRADE_OK;
}
uint8_t st_game_refuel(STGame *g,uint8_t parsecs){
    uint8_t space;
    if(!parsecs)return ST_TRADE_NONE;
    space=(uint8_t)(st_game_fuel_tanks(g)-g->fuel);
    if(!space)return ST_TRADE_NONE;
    if(parsecs>space)parsecs=space;
    if(parsecs>g->credits/st_game_fuel_cost(g))
        parsecs=(uint8_t)(g->credits/st_game_fuel_cost(g));
    if(!parsecs)return ST_TRADE_NO_FUNDS;
    g->fuel+=parsecs;g->credits-=(uint32_t)parsecs*st_game_fuel_cost(g);
    return ST_TRADE_OK;
}
uint8_t st_game_travel(STGame *g,uint8_t destination){
    uint8_t wormhole,dist;
    if(destination>=ST_SYSTEMS || destination==g->current)return ST_TRAVEL_INVALID;
    wormhole=st_is_wormhole_route(&g->galaxy,g->current,destination);
    dist=st_rounded_distance(&g->galaxy.systems[g->current],
                              &g->galaxy.systems[destination]);
    if(!wormhole){
        if(dist>st_game_fuel_tanks(g))return ST_TRAVEL_TOO_FAR;
        if(dist>g->fuel)return ST_TRAVEL_NO_FUEL;
        g->fuel-=dist;
    } else {
        uint32_t fee=(uint32_t)st_game_fuel_cost(g)*25u;
        if(g->credits<fee)return ST_TRAVEL_NO_FUNDS;
        g->credits-=fee;
    }
    g->galaxy.systems[g->current].countdown=(uint8_t)(3u+g->difficulty);
    ++g->days;
    g->current=destination;
    st_advance_worlds(&g->galaxy,g->difficulty);
    st_game_quotes(g);
    return ST_TRADE_OK;
}
