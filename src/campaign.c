/* Adapted from Space Trader 1.2.2 Src/Traveler.c, Global.c,
 * SystemInfoEvent.c, SpecialEvent.c and Skill.c.
 * Copyright (C) 2000-2005 Pieter Spronck. GPL-2.0-or-later.
 */
#ifdef __SDCC
#pragma bank 11
#endif
#include "campaign.h"
#include "crew.h"
#include "cargo_quests.h"
#include <string.h>

enum { FIRST_MOON=0, FIRST_SKILL=4, FIRST_RECORD=7, FIRST_CARGO=10,
       MEDICINE_PICKUP=13, ARTIFACT_PICKUP=14, ARTIFACT_DELIVERY=15 };

/* Reserve fixed destinations of the original campaign, including those
 * whose encounter logic has not yet been ported. */
static uint8_t fixed_world(uint8_t world){
    switch(world){
        case 0: case 6: case 17: case 22: case 32: case 41:
        case 50: case 59: case 67: case 82: case 109: case 118:
            return 1u;
        default:return 0u;
    }
}
static uint8_t occupied(const STGame *g,uint8_t world){
    uint8_t i;
    if(fixed_world(world) || world==g->current)return 1u;
    for(i=0;i<ST_CAMPAIGN_LOCATIONS;i++)
        if(g->campaign.locations[i]==world)return 1u;
    return 0u;
}
static uint8_t placement_roll(uint32_t *rng){
    uint32_t x=*rng;
    x^=x<<13; x^=x>>17; x^=x<<5;
    *rng=x;
    return (uint8_t)(1u+x%(ST_SYSTEMS-1u));
}
static uint8_t place(const STGame *g,uint32_t *rng,uint8_t high_tech){
    uint8_t world;
    uint16_t attempts;
    for(attempts=0;attempts<ST_SYSTEMS;attempts++){
        world=placement_roll(rng);
        if(!occupied(g,world) &&
           (!high_tech || g->galaxy.systems[world].market.tech>=ST_TECH_LEVELS-1u))
            return world;
    }
    /* Bounded fallback for ordinary events, not for the optional artifact
     * destination (the Palm version also stops after 120 attempts). */
    if(!high_tech){
        for(world=1u;world<ST_SYSTEMS;world++)
            if(!occupied(g,world))return world;
    }
    return ST_EVENT_NO_LOCATION;
}
/* Original placement: choose the closest unused system at least 70
 * parsecs from Gemulon; do not move any already-persisted event. */
void st_campaign_expand(STGame *g) ST_GAME_BANKED {
    uint8_t world,best=ST_EVENT_NO_LOCATION,dist,nearest=255u;
    uint32_t rng=0x85ebca6bUL;
    memset(&g->campaign_extra,0,sizeof(g->campaign_extra));
    g->campaign_extra.jarek_location=ST_EVENT_NO_LOCATION;
    for(world=1u;world<ST_SYSTEMS;world++){
        rng=(rng^g->galaxy.systems[world].x^((uint32_t)g->galaxy.systems[world].y<<8))*16777619UL;
        if(occupied(g,world))continue;
        dist=st_travel_distance(&g->galaxy.systems[world],&g->galaxy.systems[ST_EVENT_GEMULON]);
        if(dist>=70u && dist<nearest){nearest=dist;best=world;}
    }
    g->campaign_extra.invasion_location=best;
    if(!rng)rng=1u;
    /* Jarek has one original random offer, distinct from the timed warning. */
    for(world=0u;world<ST_SYSTEMS;world++){
        uint8_t choice=placement_roll(&rng);
        if(choice!=best && !occupied(g,choice)){
            g->campaign_extra.jarek_location=choice;
            return;
        }
    }
    for(world=1u;world<ST_SYSTEMS;world++)
        if(world!=best && !occupied(g,world)){
            g->campaign_extra.jarek_location=world;
            return;
        }
}
void st_campaign_advance(STGame *g) ST_GAME_BANKED {
    uint8_t *invasion=&g->campaign_extra.invasion;
    if(*invasion>=1u && *invasion<ST_INVASION_FAILED){
        ++*invasion;
        if(*invasion==ST_INVASION_FAILED){
            g->galaxy.systems[ST_EVENT_GEMULON].market.tech=0u;
            g->galaxy.systems[ST_EVENT_GEMULON].market.politics=0u; /* Anarchy */
        }
    }
}
void st_campaign_init(STGame *g) ST_GAME_BANKED {
    uint8_t i;
    uint32_t rng=0x9e3779b9UL;
    memset(&g->campaign,0,sizeof(g->campaign));
    memset(g->campaign.locations,ST_EVENT_NO_LOCATION,ST_CAMPAIGN_LOCATIONS);
    /* This port has a different PRNG from Palm OS. Keep the established
     * galaxy and market streams unchanged, including migrated v5-v7 games. */
    for(i=0;i<ST_SYSTEMS;i++)
        rng=(rng^g->galaxy.systems[i].x^((uint32_t)g->galaxy.systems[i].y<<8))*16777619UL;
    if(!rng)rng=1u;
    g->campaign.locations[ARTIFACT_DELIVERY]=place(g,&rng,1u);
    for(i=0;i<ARTIFACT_DELIVERY;i++){
        if(i==ARTIFACT_PICKUP && g->campaign.locations[ARTIFACT_DELIVERY]==ST_EVENT_NO_LOCATION)
            continue;
        g->campaign.locations[i]=place(g,&rng,0u);
    }
    st_campaign_expand(g);
}
uint8_t st_campaign_valid(const STGame *g) ST_GAME_BANKED {
    uint8_t i,j,w;
    if(g->campaign.moon_bought>1u || g->campaign.medicine>2u || g->campaign.artifact>1u)
        return 0u;
    for(i=0;i<ST_CAMPAIGN_LOCATIONS;i++){
        w=g->campaign.locations[i];
        if(w==ST_EVENT_NO_LOCATION)continue;
        if(w>=ST_SYSTEMS || fixed_world(w))return 0u;
        for(j=0;j<i;j++)if(g->campaign.locations[j]==w)return 0u;
    }
    if(g->campaign_extra.jarek>2u || g->campaign_extra.invasion>ST_INVASION_ACKNOWLEDGED)return 0u;
    if((g->campaign_extra.jarek && g->campaign_extra.jarek_location!=ST_EVENT_NO_LOCATION) ||
       (g->campaign_extra.invasion && g->campaign_extra.invasion_location!=ST_EVENT_NO_LOCATION))return 0u;
    w=g->campaign_extra.jarek_location;
    if(w!=ST_EVENT_NO_LOCATION){
        if(w>=ST_SYSTEMS || fixed_world(w) || w==g->campaign_extra.invasion_location)return 0u;
        for(i=0;i<ST_CAMPAIGN_LOCATIONS;i++)if(g->campaign.locations[i]==w)return 0u;
    }
    w=g->campaign_extra.invasion_location;
    if(w!=ST_EVENT_NO_LOCATION){
        if(w>=ST_SYSTEMS || fixed_world(w) ||
           st_travel_distance(&g->galaxy.systems[w],&g->galaxy.systems[ST_EVENT_GEMULON])<70u)return 0u;
        for(i=0;i<ST_CAMPAIGN_LOCATIONS;i++)if(g->campaign.locations[i]==w)return 0u;
    }
    if(g->campaign.medicine && g->campaign.locations[MEDICINE_PICKUP]!=ST_EVENT_NO_LOCATION)
        return 0u;
    if(g->campaign.artifact &&
       (g->campaign.locations[ARTIFACT_PICKUP]!=ST_EVENT_NO_LOCATION ||
        g->campaign.locations[ARTIFACT_DELIVERY]==ST_EVENT_NO_LOCATION))return 0u;
    return 1u;
}
static uint8_t local_index(const STGame *g){
    uint8_t i;
    for(i=0;i<ST_CAMPAIGN_LOCATIONS;i++)
        if(g->campaign.locations[i]==g->current)return i;
    return ST_EVENT_NO_LOCATION;
}
uint8_t st_campaign_open_quests(const STGame *g) ST_GAME_BANKED {
    return (uint8_t)((g->campaign.moon_bought!=0u)+(g->campaign.medicine==1u)+
        (g->campaign.artifact!=0u)+(g->campaign_extra.jarek==1u)+
        ((g->campaign_extra.invasion>=1u && g->campaign_extra.invasion<7u) ||
         g->campaign_extra.invasion==ST_INVASION_REWARD)+
        (st_reactor_active(g) || g->cargo_quests.reactor==ST_REACTOR_REWARD)+
        (st_tribbles(g)!=0u));
}
uint8_t st_campaign_event(const STGame *g) ST_GAME_BANKED {
    uint8_t i;
    if(g->game_over || g->encounter.active || g->current>=ST_SYSTEMS)return ST_EVENT_NONE;
    if(g->current==ST_EVENT_UTOPIA && g->campaign.moon_bought)return ST_EVENT_MOON_CLAIM;
    if(g->current==ST_EVENT_JAPORI && g->campaign.medicine==1u)return ST_EVENT_MEDICINE_DELIVERY;
    if(g->current==ST_EVENT_DEVIDIA && g->campaign_extra.jarek==1u)return ST_EVENT_JAREK_DELIVERY;
    if(g->current==ST_EVENT_GEMULON){
        i=g->campaign_extra.invasion;
        if(i>=1u && i<ST_INVASION_FAILED)return ST_EVENT_INVASION_RESCUED;
        if(i==ST_INVASION_FAILED)return ST_EVENT_INVASION_FAILED;
        if(i==ST_INVASION_REWARD)return ST_EVENT_COMPACTOR;
    }
    if(g->current==g->campaign_extra.jarek_location && !g->campaign_extra.jarek && g->police_score>=-5 && st_campaign_open_quests(g)<=3u)
        return ST_EVENT_JAREK_PICKUP;
    if(g->current==g->campaign_extra.invasion_location && !g->campaign_extra.invasion && st_campaign_open_quests(g)<=3u)
        return ST_EVENT_INVASION_WARNING;
    i=local_index(g);
    if(i==ST_EVENT_NO_LOCATION)return st_cargo_quest_event(g);
    if(i<FIRST_SKILL){
        int32_t worth=st_game_ship_tradein(g)+(int32_t)g->credits-(int32_t)g->debt;
        return !g->campaign.moon_bought && worth>=400000L ? ST_EVENT_MOON_SALE : ST_EVENT_NONE;
    }
    if(i<FIRST_RECORD)return ST_EVENT_SKILL;
    if(i<FIRST_CARGO)return g->police_score< -5 ? ST_EVENT_ERASE_RECORD : ST_EVENT_NONE;
    if(i<MEDICINE_PICKUP)
        return st_game_cargo_bays(g)>=st_game_hold(g)+3u ? ST_EVENT_CARGO : ST_EVENT_NONE;
    if(i==MEDICINE_PICKUP)
        return !g->campaign.medicine && g->police_score>=-5 && st_campaign_open_quests(g)<=3u ? ST_EVENT_MEDICINE_PICKUP : ST_EVENT_NONE;
    if(i==ARTIFACT_PICKUP)
        return !g->campaign.artifact && g->police_score>=-5 && st_campaign_open_quests(g)<=3u ? ST_EVENT_ARTIFACT_PICKUP : ST_EVENT_NONE;
    return g->campaign.artifact ? ST_EVENT_ARTIFACT_DELIVERY : ST_EVENT_NONE;
}
static void increase_skill(STGame *g){
    uint8_t choice;
    uint8_t *skills[4]={&g->commander_pilot,&g->commander_fighter,
                       &g->commander_trader,&g->commander_engineer};
    if(*skills[0]>=10u && *skills[1]>=10u && *skills[2]>=10u && *skills[3]>=10u)return;
    do { choice=(uint8_t)st_random(&g->galaxy,4u); } while(*skills[choice]>=10u);
    ++*skills[choice];
    st_crew_refresh(g);
}
uint8_t st_campaign_accept(STGame *g) ST_GAME_BANKED {
    uint8_t event=st_campaign_event(g),i,good,slot=ST_SLOTS;
    uint32_t price=0u,services;
    if(event>=ST_EVENT_REACTOR_PICKUP)return st_cargo_quest_accept(g,event);
    switch(event){
        case ST_EVENT_MOON_SALE:price=ST_EVENT_MOON_PRICE;break;
        case ST_EVENT_SKILL:price=ST_EVENT_SKILL_PRICE;break;
        case ST_EVENT_ERASE_RECORD:price=ST_EVENT_RECORD_PRICE;break;
        case ST_EVENT_CARGO:price=ST_EVENT_CARGO_PRICE;break;
        case ST_EVENT_MEDICINE_PICKUP:
            if(st_game_cargo_bays(g)<st_game_hold(g)+ST_EVENT_MEDICINE_BAYS)return ST_TRADE_NO_SPACE;
            break;
        case ST_EVENT_JAREK_PICKUP:
            if(st_crew_occupied_berths(g)>=st_crew_capacity(g->ship_type))return ST_TRADE_NO_SLOT;
            break;
        case ST_EVENT_COMPACTOR:
            for(slot=0u;slot<st_shiptypes[g->ship_type].gadget_slots;slot++)if(g->gadget[slot]<0)break;
            if(slot>=st_shiptypes[g->ship_type].gadget_slots)return ST_TRADE_NO_SLOT;
            break;
        case ST_EVENT_MEDICINE_DELIVERY:case ST_EVENT_ARTIFACT_PICKUP:
        case ST_EVENT_ARTIFACT_DELIVERY:case ST_EVENT_JAREK_DELIVERY:
        case ST_EVENT_INVASION_WARNING:case ST_EVENT_INVASION_RESCUED:
        case ST_EVENT_INVASION_FAILED:break;
        default:return ST_TRADE_UNAVAILABLE; /* Moon claim is a ranked ending. */
    }
    if(price){
        services=st_game_next_service_cost(g);
        if(g->credits<price || g->credits-price<services)return ST_TRADE_NO_FUNDS;
    }
    g->credits-=price;
    switch(event){
        case ST_EVENT_MOON_SALE:g->campaign.moon_bought=1u;break;
        case ST_EVENT_SKILL:increase_skill(g);break;
        case ST_EVENT_ERASE_RECORD:
            st_game_set_police_score(g,0);
            break;
        case ST_EVENT_CARGO:
            good=(uint8_t)st_random(&g->galaxy,ST_GOODS);
            g->cargo[good]+=3u;
            g->cost_basis[good]+=price;
            break;
        case ST_EVENT_MEDICINE_PICKUP:g->campaign.medicine=1u;break;
        case ST_EVENT_MEDICINE_DELIVERY:
            g->campaign.medicine=2u;
            increase_skill(g);increase_skill(g);break;
        case ST_EVENT_ARTIFACT_PICKUP:g->campaign.artifact=1u;break;
        case ST_EVENT_JAREK_PICKUP:
            g->campaign_extra.jarek=1u;
            g->campaign_extra.jarek_location=ST_EVENT_NO_LOCATION;break;
        case ST_EVENT_JAREK_DELIVERY:
            g->campaign_extra.jarek=2u;st_crew_refresh(g);break;
        case ST_EVENT_INVASION_WARNING:
            g->campaign_extra.invasion=1u;
            g->campaign_extra.invasion_location=ST_EVENT_NO_LOCATION;break;
        case ST_EVENT_INVASION_RESCUED:g->campaign_extra.invasion=ST_INVASION_REWARD;break;
        case ST_EVENT_INVASION_FAILED:g->campaign_extra.invasion=ST_INVASION_ACKNOWLEDGED;break;
        case ST_EVENT_COMPACTOR:
            g->gadget[slot]=ST_GADGET_FUEL_COMPACTOR;
            g->fuel=st_game_fuel_tanks(g);
            g->campaign_extra.invasion=ST_INVASION_COMPLETE;break;
        case ST_EVENT_ARTIFACT_DELIVERY:
            g->campaign.artifact=0u;
            if(g->credits>ST_MAX_CREDITS-ST_EVENT_ARTIFACT_REWARD)g->credits=ST_MAX_CREDITS;
            else g->credits+=ST_EVENT_ARTIFACT_REWARD;
            break;
    }
    i=local_index(g);
    if(i!=ST_EVENT_NO_LOCATION)g->campaign.locations[i]=ST_EVENT_NO_LOCATION;
    return ST_TRADE_OK;
}
void st_campaign_lost_cargo(STGame *g) ST_GAME_BANKED {
    if(g->campaign.medicine==1u)g->campaign.medicine=0u;
    g->campaign.artifact=0u;
    if(g->campaign_extra.jarek==1u)g->campaign_extra.jarek=0u;
    st_cargo_quests_lost(g);
}
