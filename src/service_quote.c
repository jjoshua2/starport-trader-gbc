/* GPL-2.0-or-later. Controller convenience around existing service functions. */
#ifdef __SDCC
#pragma bank 2
#endif
#include "service_quote.h"
void st_game_service_quote(const STGame *g,uint8_t mode,STServiceQuote *q) ST_GAME_BANKED {
    uint32_t cash=g->credits;
    uint16_t cap,unit;
    q->fuel=0u;q->hull=0u;q->fuel_cost=0UL;q->repair_cost=0UL;
    if(g->encounter.active || g->game_over)return;
    if(mode&ST_SERVICE_FUEL){
        cap=st_game_fuel_tanks(g);unit=st_game_fuel_cost(g);
        if(g->fuel<cap){
            q->fuel=(uint8_t)(cap-g->fuel);
            if(unit && (uint32_t)q->fuel*unit>cash)q->fuel=(uint8_t)(cash/unit);
            q->fuel_cost=(uint32_t)q->fuel*unit;
            cash-=q->fuel_cost;
        }
    }
    if(mode&ST_SERVICE_REPAIR){
        cap=st_game_hull_max(g);unit=st_shiptypes[g->ship_type].repair_cost;
        if(g->hull<cap){
            q->hull=cap-g->hull;
            if(unit && (uint32_t)q->hull*unit>cash)q->hull=(uint16_t)(cash/unit);
            q->repair_cost=(uint32_t)q->hull*unit;
        }
    }
}
uint8_t st_game_service_apply(STGame *g,uint8_t mode) ST_GAME_BANKED {
    STServiceQuote q;
    uint8_t changed=0u;
    st_game_service_quote(g,mode,&q);
    if(q.fuel && st_game_refuel(g,q.fuel)==ST_TRADE_OK)changed=1u;
    if(q.hull && st_game_repair(g,q.hull)==ST_TRADE_OK)changed=1u;
    return changed;
}
