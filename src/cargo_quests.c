/* Space Trader 1.2.2 Traveler.c, SpecialEvent.c, Cargo.c, ShipPrice.c,
 * BuyShipEvent.c. Original copyright (C) 2000-2005 Pieter Spronck.
 * GPL-2.0-or-later. Police inspection/arrest and bribes use the port's existing law bridge;
 * special blackmail/rare contact behavior is still pending.
 */
#ifdef __SDCC
#pragma bank 14
#endif
#include "cargo_quests.h"
#include "campaign.h"
#ifndef __SDCC
#include <assert.h>
#endif
#include "career.h"
#include "recovery.h"
#include <string.h>

static uint8_t old_event_at(const STGame *g,uint8_t w){
    uint8_t i;
    switch(w){
        case 0:case 6:case 17:case 22:case 32:case 41:case 50:
        case 59:case 67:case 82:case 109:case 118:return 1u;
    }
    if(w==g->campaign_extra.jarek_location || w==g->campaign_extra.invasion_location ||
       w==g->wild.location)return 1u;
    for(i=0u;i<ST_CAMPAIGN_LOCATIONS;i++)if(g->campaign.locations[i]==w)return 1u;
    return 0u;
}
static uint8_t used(const STGame *g,uint8_t w){
    uint8_t i;
    if(w==g->current || old_event_at(g,w))return 1u;
    for(i=0;i<ST_CARGO_QUEST_LOCATIONS;i++)if(g->cargo_quests.locations[i]==w)return 1u;
    return 0u;
}
static uint8_t roll_place(uint32_t *rng){
#if defined(ST_SUB2_REFERENCE) || defined(ST_RNG_LEGACY) || defined(ST_GENERATION_REFERENCE)
    uint32_t x=*rng;
    x^=x<<13;x^=x>>17;x^=x<<5;*rng=x;
    return (uint8_t)(1u+x%(ST_SYSTEMS-1u));
#else
    return (uint8_t)(1u+st_seed_roll(rng,ST_SYSTEMS-1u));
#endif
}
void st_cargo_quests_init(STGame *g) ST_GAME_BANKED {
    uint32_t seed=0xc2b2ae35UL;
    uint8_t i,w,best=ST_EVENT_NO_LOCATION;
    uint16_t tries;
    memset(&g->cargo_quests,0,sizeof(g->cargo_quests));
    memset(g->cargo_quests.locations,ST_EVENT_NO_LOCATION,ST_CARGO_QUEST_LOCATIONS);
    /* Closest unused system at least 70 parsecs from Nix. */
    seed=st_quest_init_seed(&g->galaxy,seed,1u);
#ifndef ST_QUEST_SCAN_REFERENCE
    best=st_quest_nearest_unused(g,ST_REACTOR_NIX,ST_QUEST_SCAN_CARGO);
#endif
#if !defined(__SDCC) || defined(ST_QUEST_SCAN_REFERENCE)
    {
        uint8_t reference=ST_EVENT_NO_LOCATION;
        uint16_t upper=0u;
        for(w=1u;w<ST_SYSTEMS;w++){
            if(used(g,w))continue;
            if(st_quest_distance_improves(st_squared_distance(&g->galaxy.systems[w],
                                         &g->galaxy.systems[ST_REACTOR_NIX]),&upper))reference=w;
        }
#ifdef ST_QUEST_SCAN_REFERENCE
        best=reference;
#else
        assert(best==reference);
#endif
    }
#endif
    g->cargo_quests.locations[ST_REACTOR_OFFER]=best;
    if(!seed)seed=1u;
    /* One Merchant Prince and three collectors. */
    for(i=ST_TRIBBLE_OFFER;i<ST_CARGO_QUEST_LOCATIONS;i++){
        for(tries=0u;tries<ST_SYSTEMS;tries++){
            w=roll_place(&seed);
            if(!used(g,w))break;
        }
        if(tries==ST_SYSTEMS)
            for(w=1u;w<ST_SYSTEMS;w++)if(!used(g,w))break;
        if(w<ST_SYSTEMS)g->cargo_quests.locations[i]=w;
    }
}
uint32_t st_tribbles(const STGame *g) ST_GAME_BANKED {
    const uint8_t *p=g->cargo_quests.tribbles;
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16);
}
void st_tribbles_set(STGame *g,uint32_t count) ST_GAME_BANKED {
    uint8_t *p=g->cargo_quests.tribbles;
    if(count>ST_TRIBBLE_MAX)count=ST_TRIBBLE_MAX;
    p[0]=(uint8_t)count;p[1]=(uint8_t)(count>>8);p[2]=(uint8_t)(count>>16);
}
uint8_t st_reactor_active(const STGame *g) ST_GAME_BANKED {
    return g->cargo_quests.reactor>0u && g->cargo_quests.reactor<=ST_REACTOR_MELTDOWN;
}
uint8_t st_reactor_bays(const STGame *g) ST_GAME_BANKED {
    return st_reactor_active(g) ? (uint8_t)(15u-(g->cargo_quests.reactor-1u)/2u) : 0u;
}
uint8_t st_cargo_quests_valid(const STGame *g) ST_GAME_BANKED {
    uint8_t i,j,w;
    if(g->cargo_quests.reactor>ST_REACTOR_COMPLETE ||
       g->cargo_quests.arrival_pending>1u || g->cargo_quests.notice>ST_CARGO_NOTICE_OG ||
       st_tribbles(g)>ST_TRIBBLE_MAX)return 0u;
    if(g->cargo_quests.reactor && g->cargo_quests.locations[ST_REACTOR_OFFER]!=ST_EVENT_NO_LOCATION)return 0u;
    for(i=0u;i<ST_CARGO_QUEST_LOCATIONS;i++){
        w=g->cargo_quests.locations[i];
        if(w==ST_EVENT_NO_LOCATION)continue;
        if(w>=ST_SYSTEMS || old_event_at(g,w))return 0u;
        for(j=0u;j<i;j++)if(g->cargo_quests.locations[j]==w)return 0u;
        if(i==ST_REACTOR_OFFER &&
           st_travel_distance(&g->galaxy.systems[w],&g->galaxy.systems[ST_REACTOR_NIX])<70u)return 0u;
    }
    return 1u;
}
uint8_t st_tribble_buyer_at(const STGame *g,uint8_t world) ST_GAME_BANKED {
    uint8_t i;
    if(world>=ST_SYSTEMS)return 0u;
    for(i=ST_TRIBBLE_FIRST_BUYER;i<ST_CARGO_QUEST_LOCATIONS;i++)
        if(g->cargo_quests.locations[i]==world)return 1u;
    return 0u;
}
uint8_t st_cargo_quest_event(const STGame *g) ST_GAME_BANKED {
    if(g->game_over || g->encounter.active || g->current>=ST_SYSTEMS)return ST_EVENT_NONE;
    if(g->current==ST_REACTOR_NIX){
        if(st_reactor_active(g) && g->cargo_quests.reactor<ST_REACTOR_MELTDOWN)return ST_EVENT_REACTOR_DELIVER;
        if(g->cargo_quests.reactor==ST_REACTOR_REWARD)return ST_EVENT_MORGAN_LASER;
    }
    if(g->current==g->cargo_quests.locations[ST_REACTOR_OFFER] &&
       !g->cargo_quests.reactor && g->police_score< -5 && g->reputation>=40u &&
       st_campaign_open_quests(g)<=3u)return ST_EVENT_REACTOR_PICKUP;
    if(g->current==g->cargo_quests.locations[ST_TRIBBLE_OFFER] &&
       st_campaign_open_quests(g)<=3u)return ST_EVENT_TRIBBLE_BUY;
    if(st_tribbles(g) && st_tribble_buyer_at(g,g->current))return ST_EVENT_TRIBBLE_SELL;
    return ST_EVENT_NONE;
}
uint8_t st_morgan_laser_slot(const STGame *g) ST_GAME_BANKED {
    uint8_t i;
    for(i=0u;i<st_shiptypes[g->ship_type].weapon_slots;i++)if(g->weapon[i]<0)return i;
    return ST_SLOTS;
}
uint8_t st_cargo_quest_accept_status(const STGame *g,uint8_t event) ST_GAME_BANKED {
    if(event==ST_EVENT_REACTOR_PICKUP && st_game_cargo_bays(g)<st_game_hold(g)+15u)
        return ST_TRADE_NO_SPACE;
    if(event==ST_EVENT_MORGAN_LASER && st_morgan_laser_slot(g)==ST_SLOTS)
        return ST_TRADE_NO_SLOT;
    if(event==ST_EVENT_TRIBBLE_BUY && st_game_spendable(g)<ST_TRIBBLE_PRICE)
        return ST_TRADE_NO_FUNDS;
    return ST_TRADE_OK;
}
uint8_t st_cargo_quest_accept(STGame *g,uint8_t event) ST_GAME_BANKED {
    uint8_t i,status;
    uint32_t reward;
    if(st_cargo_quest_event(g)!=event)return ST_TRADE_UNAVAILABLE;
    status=st_cargo_quest_accept_status(g,event);
    if(status!=ST_TRADE_OK)return status;
    switch(event){
        case ST_EVENT_REACTOR_PICKUP:
            /* The offer screen explicitly warns that Wild will disembark. */
            if(g->wild.status==1u)g->wild.status=0u;
            g->cargo_quests.reactor=1u;
            g->cargo_quests.locations[ST_REACTOR_OFFER]=ST_EVENT_NO_LOCATION;
            return ST_TRADE_OK;
        case ST_EVENT_REACTOR_DELIVER:
            g->cargo_quests.reactor=ST_REACTOR_REWARD;
            g->cargo_quests.notice=ST_CARGO_NOTICE_NONE;
            return ST_TRADE_OK;
        case ST_EVENT_MORGAN_LASER:
            i=st_morgan_laser_slot(g);
            g->weapon[i]=3;
            g->cargo_quests.reactor=ST_REACTOR_COMPLETE;
            return ST_TRADE_OK;
        case ST_EVENT_TRIBBLE_BUY:
            g->credits-=ST_TRIBBLE_PRICE;
            st_tribbles_set(g,1u);
            g->cargo_quests.locations[ST_TRIBBLE_OFFER]=ST_EVENT_NO_LOCATION;
            return ST_TRADE_OK;
        case ST_EVENT_TRIBBLE_SELL:
            reward=st_tribbles(g)>>1;
            g->credits=reward>ST_MAX_CREDITS-g->credits ? ST_MAX_CREDITS : g->credits+reward;
            st_tribbles_set(g,0u);
            for(i=ST_TRIBBLE_FIRST_BUYER;i<ST_CARGO_QUEST_LOCATIONS;i++)
                if(g->cargo_quests.locations[i]==g->current)g->cargo_quests.locations[i]=ST_EVENT_NO_LOCATION;
            return ST_TRADE_OK;
        default:return ST_TRADE_UNAVAILABLE;
    }
}
void st_cargo_quests_depart_elapsed(STGame *g,uint8_t elapsed) ST_GAME_BANKED {
    g->cargo_quests.notice=ST_CARGO_NOTICE_NONE;
    if(elapsed && st_reactor_active(g) && g->cargo_quests.reactor<ST_REACTOR_MELTDOWN)++g->cargo_quests.reactor;
    g->cargo_quests.arrival_pending=(uint8_t)(st_reactor_active(g) || st_tribbles(g)!=0u);
}
void st_cargo_quests_depart(STGame *g) ST_GAME_BANKED {st_cargo_quests_depart_elapsed(g,1u);}
static uint32_t population_roll(STGame *g,uint32_t limit){
    if(limit<=65535UL)return st_random(&g->galaxy,(uint16_t)limit);
    (void)st_random(&g->galaxy,65535u);
    return g->galaxy.rng_state%limit;
}
void st_cargo_quests_arrive(STGame *g) ST_GAME_BANKED {
    uint32_t population,limit;
    uint16_t old,remaining,eaten;
    uint8_t fed=0u;
    if(!g->cargo_quests.arrival_pending)return;
    g->cargo_quests.arrival_pending=0u;
    if(g->cargo_quests.reactor==ST_REACTOR_MELTDOWN){
        /* A meltdown is fatal even with an intact hull. Preserve the
         * pre-loss hull for the original insurance and defeat valuation;
         * game_over, not hull damage, makes the result non-playable. */
        if(!st_recovery_on_meltdown(g))g->game_over=ST_CAREER_PENDING_DEFEAT;
        g->cargo_quests.notice=ST_CARGO_NOTICE_MELTDOWN;
        return;
    }
    if(g->cargo_quests.reactor==2u)g->cargo_quests.notice=ST_CARGO_NOTICE_REACTOR;
    if(g->cargo_quests.reactor==16u || g->cargo_quests.reactor==18u)
        g->cargo_quests.notice=ST_CARGO_NOTICE_DANGER;
    population=st_tribbles(g);
    if(!population)return;
    if(st_reactor_active(g)){
        population/=2u;
        if(population<10u)population=0u;
        if(!g->cargo_quests.notice)g->cargo_quests.notice=ST_CARGO_NOTICE_RADIATION;
    }else if(g->cargo[ST_GOOD_CRYSTALS]){
        population=1u+st_random(&g->galaxy,3u);
        eaten=(uint16_t)(1u+st_random(&g->galaxy,3u));
        old=g->cargo[ST_GOOD_CRYSTALS];
        if(eaten>old)eaten=old;
        remaining=(uint16_t)(old-eaten);
        g->cost_basis[ST_GOOD_CRYSTALS]=g->cost_basis[ST_GOOD_CRYSTALS]*remaining/old;
        g->cargo[ST_GOOD_CRYSTALS]=remaining;
        g->cargo[ST_GOOD_FURS]+=eaten;
        g->cargo_quests.notice=ST_CARGO_NOTICE_CRYSTALS;
    }else if(g->cargo[ST_GOOD_FOOD]){
        old=g->cargo[ST_GOOD_FOOD];
        population+=100u+st_random(&g->galaxy,(uint16_t)(old*100u));
        remaining=st_random(&g->galaxy,old);
        g->cost_basis[ST_GOOD_FOOD]=g->cost_basis[ST_GOOD_FOOD]*remaining/old;
        g->cargo[ST_GOOD_FOOD]=remaining;
        fed=1u;g->cargo_quests.notice=ST_CARGO_NOTICE_FOOD;
    }
    if(population && population<ST_TRIBBLE_MAX){
        limit=population>>(fed?0u:1u);
        if(!limit)limit=1u;
        population+=1u+population_roll(g,limit);
    }
    st_tribbles_set(g,population);
}
void st_cargo_quests_lost(STGame *g) ST_GAME_BANKED {
    if(st_reactor_active(g))g->cargo_quests.reactor=0u;
    st_tribbles_set(g,0u);
    g->cargo_quests.arrival_pending=0u;
    g->cargo_quests.notice=ST_CARGO_NOTICE_NONE;
}
