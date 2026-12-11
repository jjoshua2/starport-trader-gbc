/* GPL-2.0-or-later. Controller convenience around existing service functions. */
#ifdef __SDCC
#pragma bank 2
#endif
#include "service_quote.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "scenario_rules.h"
#endif
#include "bank_rules.h"
#include "crew.h"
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

/* Protect enough cash for a cheap basket of half the currently usable
 * empty bays (round up). Use only current published buy prices and stock;
 * no route valuation, future quote, RNG or automatic commodity purchase. */
static uint32_t cargo_reserve(const STGame *g){
    uint8_t left=(st_game_market_buy_space(g)+1u)/2u,i,chosen;
    uint16_t seen=0u,best,n;
    uint32_t reserve=0UL;
    const STSystem *world=&g->galaxy.systems[g->current];
    while(left){
        best=0u;chosen=ST_GOODS;
        for(i=0u;i<ST_GOODS;i++){
            uint16_t price=st_game_port_buy_price(g,i);
            if(!(seen&(1u<<i)) && world->stock[i] && price && (!best || price<best)){
                best=price;chosen=i;
            }
        }
        if(chosen==ST_GOODS)break;
        seen|=(uint16_t)(1u<<chosen);
        n=world->stock[chosen];if(n>left)n=left;
        reserve+=(uint32_t)n*best;
        left-=(uint8_t)n;
    }
    /* Sparse/empty ports still need next-port working capital. The
     * fallback is a provisional 20 credits for each unfilled reserve bay,
     * not a quote, a prediction, or a promise of a profitable commodity. */
    return reserve+(uint32_t)left*20u;
}
/* Cheapest reachable exit using the original rounded Euclidean range,
 * installed tank and directed wormhole fee. No destination is selected or
 * revealed by this computation. Avoid 120 square roots: one improving
 * squared-distance scan, then a single exact distance calculation. */
static uint16_t departure_cash(const STGame *g,uint8_t *fuel_needed){
    uint8_t i,nearest=ST_SYSTEMS,wormhole=ST_SYSTEMS,cap=st_game_fuel_tanks(g),unit=st_game_fuel_cost(g);
    uint16_t best=(uint16_t)cap*(cap+1u)+1u,cost=UINT16_MAX;
#ifdef ST_ACHIEVEMENT_REVIEW
    uint8_t reverse=ST_SYSTEMS;
#endif
    const STSystem *home=&g->galaxy.systems[g->current];
    *fuel_needed=0u;
    for(i=0u;i<ST_WORMHOLES;i++)if(g->galaxy.wormholes[i]==g->current){
        wormhole=g->galaxy.wormholes[i+1u==ST_WORMHOLES?0u:i+1u];
#ifdef ST_ACHIEVEMENT_REVIEW
        if(g->galaxy.scenario==ST_RULE_NETWORK)reverse=g->galaxy.wormholes[i?i-1u:ST_WORMHOLES-1u];
#endif
        break;
    }
    for(i=0u;i<ST_SYSTEMS;i++){
        const STSystem *s=&g->galaxy.systems[i];
        uint8_t dx=home->x>=s->x?home->x-s->x:s->x-home->x;
        uint8_t dy=home->y>=s->y?home->y-s->y:s->y-home->y;
        uint16_t sq;
        if(i==g->current || i==wormhole ||
#ifdef ST_ACHIEVEMENT_REVIEW
            i==reverse ||
#endif
            dx>cap || dy>cap)continue;
        sq=st_squared_distance(home,s);
        if(sq<best){best=sq;nearest=i;}
    }
    if(nearest<ST_SYSTEMS){
        uint8_t dist=st_travel_distance(home,&g->galaxy.systems[nearest]);
        if(dist>g->fuel)*fuel_needed=dist-g->fuel;
        cost=(uint16_t)*fuel_needed*unit;
    }
    if(wormhole<ST_SYSTEMS){
        uint16_t fee=(uint16_t)unit*25u;
        if(fee<cost){cost=fee;*fuel_needed=0u;}
    }
    return cost;
}
void st_game_auto_service_quote(const STGame *g,STServiceQuote *q) ST_GAME_BANKED {
    uint8_t cap,unit,minimum,auto_fuel=(uint8_t)!!(g->preferences&ST_PREF_AUTO_FUEL);
    uint16_t max_hull,repair_unit,exit;
    uint32_t cash,fees,interest,basket,full_service;
    q->fuel=0u;q->hull=0u;q->fuel_cost=0UL;q->repair_cost=0UL;
    if(g->game_over || g->encounter.active || g->debt>ST_BANK_MAX_DEBT_FOR_TRAVEL ||
       !(g->preferences&(ST_PREF_AUTO_FUEL|ST_PREF_AUTO_REPAIR)))return;
    cap=st_game_fuel_tanks(g);max_hull=st_game_hull_max(g);
    if((!auto_fuel || g->fuel>=cap) &&
       (!(g->preferences&ST_PREF_AUTO_REPAIR) || g->hull>=max_hull))return;
    unit=st_game_fuel_cost(g);repair_unit=st_shiptypes[g->ship_type].repair_cost;
    /* Insurance increases slightly as hull/fuel are restored. Reserve the
     * premium at fully serviced value, a conservative upper bound. */
    fees=st_crew_wages(g);
    if(g->services.insurance){
        STBank bank={0};
        bank.insurance=1u;bank.no_claim=g->services.no_claim;
        full_service=(uint32_t)(cap-g->fuel)*unit+(uint32_t)(max_hull-g->hull)*repair_unit;
        fees+=st_bank_insurance_daily(&bank,st_game_ship_without_cargo(g,1u)+(int32_t)full_service);
    }
    exit=departure_cash(g,&minimum);
    if(exit==UINT16_MAX || g->credits<fees+exit)return;
    cash=g->credits-fees-exit;
    /* If auto fuel is enabled, use the departure reserve to purchase the
     * minimum necessary fuel. Otherwise keep that money available for a
     * deliberate manual refill or wormhole. */
    if(auto_fuel && minimum){q->fuel=minimum;q->fuel_cost=exit;}
    basket=cargo_reserve(g);
    interest=g->debt/10UL;
    if(g->debt && !interest)interest=1UL;
    /* Interest can become debt; don't sacrifice minimum departure fuel
     * for it. All optional service waits until trade cash + interest fit. */
    cash=cash>basket?cash-basket:0UL;
    cash=cash>interest?cash-interest:0UL;
    if(auto_fuel && g->fuel+q->fuel<cap){
        uint8_t n=cap-g->fuel-q->fuel;
        if(unit && (uint32_t)n*unit>cash)n=(uint8_t)(cash/unit);
        q->fuel+=n;q->fuel_cost+=(uint32_t)n*unit;cash-=(uint32_t)n*unit;
    }
    /* Preserve original auto-service priority: no paid auto repair while
     * automatic refueling cannot fill the tank. Manual repair is unrestricted. */
    if((g->preferences&ST_PREF_AUTO_REPAIR) &&
       (!auto_fuel || g->fuel+q->fuel>=cap) && g->hull<max_hull){
        q->hull=max_hull-g->hull;
        if(repair_unit && (uint32_t)q->hull*repair_unit>cash)q->hull=(uint16_t)(cash/repair_unit);
        q->repair_cost=(uint32_t)q->hull*repair_unit;
    }
}
void st_game_auto_service(STGame *g) ST_GAME_BANKED {
    STServiceQuote q;
    st_game_auto_service_quote(g,&q);
    if(q.fuel)(void)st_game_refuel(g,q.fuel);
    if(q.hull)(void)st_game_repair(g,q.hull);
}
