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
    if(q.fuel && st_game_refuel(g,q.fuel)==ST_TRADE_OK){
        st_service_tip_note_manual(g,ST_SERVICE_FUEL);changed=1u;
    }
    if(q.hull && st_game_repair(g,q.hull)==ST_TRADE_OK){
        st_service_tip_note_manual(g,ST_SERVICE_REPAIR);changed=1u;
    }
    return changed;
}

static uint8_t tip_shift(uint8_t mode){return mode==ST_SERVICE_REPAIR?3u:0u;}
static uint8_t tip_state(const STGame *g,uint8_t mode){
    return (uint8_t)((g->career_extension[ST_SERVICE_TIP_BYTE]>>tip_shift(mode))&7u);
}
static void tip_set(STGame *g,uint8_t mode,uint8_t value){
    uint8_t shift=tip_shift(mode),mask=(uint8_t)(7u<<shift);
    g->career_extension[ST_SERVICE_TIP_BYTE]=(uint8_t)((g->career_extension[ST_SERVICE_TIP_BYTE]&~mask)|(value<<shift));
}
static uint16_t tip_flag(uint8_t mode){return mode==ST_SERVICE_REPAIR?ST_PREF_AUTO_REPAIR:ST_PREF_AUTO_FUEL;}
void st_service_tip_note_manual(STGame *g,uint8_t mode) ST_GAME_BANKED {
    uint8_t count=tip_state(g,mode);
    if(g->preferences&tip_flag(mode)){tip_set(g,mode,ST_SERVICE_TIP_KNOWN);return;}
    if(count<ST_SERVICE_TIP_PENDING)tip_set(g,mode,count+1u);
}
uint8_t st_service_tip_pending(const STGame *g) ST_GAME_BANKED {
    if(g->game_over || g->encounter.active)return 0u;
    if(!(g->preferences&ST_PREF_AUTO_FUEL) && tip_state(g,ST_SERVICE_FUEL)==ST_SERVICE_TIP_PENDING)
        return ST_SERVICE_FUEL;
    if(!(g->preferences&ST_PREF_AUTO_REPAIR) && tip_state(g,ST_SERVICE_REPAIR)==ST_SERVICE_TIP_PENDING)
        return ST_SERVICE_REPAIR;
    return 0u;
}
void st_service_tip_answer(STGame *g,uint8_t mode,uint8_t yes) ST_GAME_BANKED {
    if(mode!=ST_SERVICE_FUEL && mode!=ST_SERVICE_REPAIR)return;
    tip_set(g,mode,ST_SERVICE_TIP_KNOWN);
    if(yes)g->preferences|=tip_flag(mode);
}
