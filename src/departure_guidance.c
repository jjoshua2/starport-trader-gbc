/* Explain existing departure/service limits using current port actions.
 * No route selection, market prediction, state copy or gameplay changes.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifdef __SDCC
#pragma bank 12
#endif
#include "departure_guidance.h"
#include "bank_rules.h"
#include "crew.h"
#include "experiment.h"
#include "trade_screen.h"

static void text(char *out,const char *value){
    uint8_t n=0u;
    while(n<ST_GUIDANCE_COLUMNS && value[n]){out[n]=value[n];++n;}
    out[n]='\0';
}
static uint8_t at_port(const STGame *g){
    return g && g->current<ST_SYSTEMS && !g->game_over && !g->encounter.active;
}
/* Each suggested funding action must cover the entire requested gap by
 * itself. Selling cargo changes net worth and therefore the loan limit;
 * never add a present loan quote to hypothetical sale proceeds. */
static uint8_t cargo_covers(const STGame *g,uint32_t needed){
    uint8_t i;
    if(needed>ST_MAX_CREDITS-g->credits)return 0u;
    for(i=0u;i<ST_GOODS;i++)if(st_trade_screen_status(g,i,1u)==ST_MARKET_READY){
        uint32_t proceeds=(uint32_t)g->cargo[i]*g->sell_price[i];
        if(proceeds>=needed)return 1u;
        needed-=proceeds;
    }
    return 0u;
}
static uint8_t gear_covers(const STGame *g,uint32_t needed){
    uint8_t category,slot;
    uint32_t refund;
    /* A single quoted sale must suffice. Keep the tank capacity and the
     * armed passenger's departure condition intact. */
    for(category=0u;category<3u;category++){
        if(category==ST_EQUIP_WEAPON && g->wild.status==1u)continue;
        for(slot=0u;slot<ST_SLOTS;slot++){
            if(category==ST_EQUIP_GADGET && g->gadget[slot]==ST_GADGET_FUEL_COMPACTOR)continue;
            if(st_game_equipment_sell_quote(g,category,slot,&refund)==ST_TRADE_OK && refund>=needed)
                return 1u;
        }
    }
    return 0u;
}
static void cash_hint(const STGame *g,uint32_t required,uint8_t travel,char *hint){
    uint32_t repayment=travel && g->debt>ST_BANK_MAX_DEBT_FOR_TRAVEL?
        g->debt-ST_BANK_MAX_DEBT_FOR_TRAVEL:0UL;
    uint32_t needed;
    text(hint,"More credits needed");
    if(required>ST_MAX_CREDITS || repayment>ST_MAX_CREDITS-required)return;
    required+=repayment;
    if(g->credits>=required){
        if(repayment)text(hint,"Bank: Repay debt");
        return;
    }
    needed=required-g->credits;
    if(cargo_covers(g,needed)){text(hint,"Market: Sell cargo");return;}
    if(!repayment && st_game_available_loan(g)>=needed &&
       (!travel || (g->debt<=ST_BANK_MAX_DEBT_FOR_TRAVEL &&
                    needed<=ST_BANK_MAX_DEBT_FOR_TRAVEL-g->debt))){
        text(hint,"Bank: Borrow");return;
    }
    if(gear_covers(g,needed))text(hint,"Shipyard: Sell gear");
}
/* Restoring fuel increases the insured value. Compute the existing
 * premium from scalars, without copying or temporarily changing STGame. */
static uint32_t fees_after_fuel(const STGame *g,uint8_t added){
    uint32_t fees=st_crew_wages(g);
    if(g->services.insurance){
        STBank bank={0};
        int32_t value=st_game_ship_without_cargo(g,1u)+
            (int32_t)added*st_shiptypes[g->ship_type].fuel_cost;
        bank.insurance=1u;bank.no_claim=g->services.no_claim;
        fees+=st_bank_insurance_daily(&bank,value);
    }
    return fees;
}
static uint8_t jump_available(const STGame *g){
    uint8_t world;
    if(g->experiment_status!=ST_EX_READY || g->debt>ST_BANK_MAX_DEBT_FOR_TRAVEL ||
       g->credits<st_game_next_service_cost(g))return 0u;
    /* Singularity still preflights a selected wormhole's toll. Verify
     * that an ordinary target exists before using the fee-only check. */
    for(world=0u;world<ST_SYSTEMS;world++)
        if(world!=g->current && !st_is_wormhole_route(&g->galaxy,g->current,world))return 1u;
    return 0u;
}
/* A replacement is sold fully fuelled. Selling its predecessor's gear
 * is a real review choice. An owned compactor already provides 18 pc;
 * retaining it cannot solve a gap beyond the current full-tank range. */
static uint8_t wider_hull_available(const STGame *g,uint8_t distance){
    uint8_t hull;
    int32_t delta;
    for(hull=0u;hull<ST_BUYABLE_SHIPS;hull++){
        if(st_shiptypes[hull].fuel_tanks>=distance &&
           st_game_ship_offer(g,hull,0u,&delta)==ST_TRADE_OK)return 1u;
    }
    return 0u;
}
void st_departure_map_guidance(const STGame *g,STDepartureGuidance *out) ST_GAME_BANKED {
    uint8_t i,nearest=ST_SYSTEMS,distance,capacity,missing;
    uint16_t best=UINT16_MAX;
    uint32_t fees,required;
    STServiceQuote quote;
    out->hint[0]='\0';text(out->reason,"Travel unavailable");
    if(!at_port(g))return;
    /* Query the real directed predicate, including the Network reverse
     * edge. Any existing wormhole means this is not a fuel-range block. */
    for(i=0u;i<ST_WORMHOLES;i++)
        if(st_is_wormhole_route(&g->galaxy,g->current,g->galaxy.wormholes[i])){
            text(out->reason,"Wormhole in range");text(out->hint,"Review voyage costs");return;
        }
    for(i=0u;i<ST_SYSTEMS;i++)if(i!=g->current){
        uint16_t squared=st_squared_distance(&g->galaxy.systems[g->current],&g->galaxy.systems[i]);
        if(squared<best){best=squared;nearest=i;}
    }
    if(nearest==ST_SYSTEMS)return;
    distance=st_travel_distance(&g->galaxy.systems[g->current],&g->galaxy.systems[nearest]);
    if(distance<=g->fuel){
        text(out->reason,"Route in fuel range");text(out->hint,"Review voyage costs");return;
    }
    capacity=st_game_fuel_tanks(g);
    if(distance>capacity){
        text(out->reason,"Tank range too short");
        text(out->hint,jump_available(g)?"Galaxy: Singularity":
            wider_hull_available(g,distance)?"Shipyard: Buy ship":"No suitable hull now");
        return;
    }
    text(out->reason,"Fuel below range");
    st_game_service_quote(g,ST_SERVICE_FUEL,&quote);
    fees=fees_after_fuel(g,quote.fuel);
    /* Service buys the maximum affordable fill, not a chosen minimum.
     * Only recommend it directly when that exact quote leaves enough
     * cash for the resulting fees and debt does not prevent departure. */
    if(g->fuel+quote.fuel>=distance && g->credits-quote.fuel_cost>=fees &&
       g->debt<=ST_BANK_MAX_DEBT_FOR_TRAVEL){
        text(out->hint,"Service Ship: Refuel");return;
    }
    if(jump_available(g)){text(out->hint,"Galaxy: Singularity");return;}
    missing=capacity-g->fuel;
    fees=fees_after_fuel(g,missing);
    /* With no fees, a partial fill can open a route. Otherwise funding
     * a full fill plus its exact premium prevents manual service from
     * consuming the money needed to depart. Interest may become debt. */
    required=(uint32_t)(fees?missing:distance-g->fuel)*st_game_fuel_cost(g)+fees;
    cash_hint(g,required,1u,out->hint);
}
void st_departure_voyage_hint(const STGame *g,uint8_t status,uint32_t required_cash,
                             char hint[ST_GUIDANCE_COLUMNS+1u]) ST_GAME_BANKED {
    hint[0]='\0';
    if(at_port(g) && (status==ST_TRAVEL_NO_FUNDS || status==ST_TRAVEL_DEBT_LIMIT))
        cash_hint(g,required_cash,1u,hint);
}
void st_departure_service_guidance(const STGame *g,uint8_t mode,const STServiceQuote *quote,
                                  STDepartureGuidance *out) ST_GAME_BANKED {
    uint8_t fuel_needed,hull_needed;
    uint16_t unit=UINT16_MAX;
    out->reason[0]=out->hint[0]='\0';
    if(!at_port(g)){text(out->reason,"Service unavailable");return;}
    if(quote->fuel || quote->hull){text(out->reason,"Up/Dn: Choose");return;}
    fuel_needed=g->fuel<st_game_fuel_tanks(g);
    hull_needed=g->hull<st_game_hull_max(g);
    if(!fuel_needed && !hull_needed){text(out->reason,"Ship fully serviced");return;}
    if(!(mode&ST_SERVICE_REPAIR) && !fuel_needed){text(out->reason,"Tank already full");return;}
    if(!(mode&ST_SERVICE_FUEL) && !hull_needed){text(out->reason,"Hull already sound");return;}
    fuel_needed=(uint8_t)(fuel_needed && (mode&ST_SERVICE_FUEL));
    hull_needed=(uint8_t)(hull_needed && (mode&ST_SERVICE_REPAIR));
    text(out->reason,!hull_needed?"Cannot afford fuel":
        !fuel_needed?"Cannot afford repair":"Need service credits");
    if((mode&ST_SERVICE_FUEL) && fuel_needed)unit=st_game_fuel_cost(g);
    if((mode&ST_SERVICE_REPAIR) && hull_needed && st_shiptypes[g->ship_type].repair_cost<unit)
        unit=st_shiptypes[g->ship_type].repair_cost;
    cash_hint(g,unit,0u,out->hint);
}
