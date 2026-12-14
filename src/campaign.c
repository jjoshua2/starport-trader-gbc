/* Adapted from Space Trader 1.2.2 Src/Traveler.c, Global.c,
 * SystemInfoEvent.c, SpecialEvent.c and Skill.c.
 * Copyright (C) 2000-2005 Pieter Spronck. GPL-2.0-or-later.
 */
#ifdef __SDCC
#pragma bank 11
#endif
#include "campaign.h"
#ifndef __SDCC
#include <assert.h>
#endif
#include "news.h"
#include "crew.h"
#include "cargo_quests.h"
#include "boss_quests.h"
#include "experiment.h"
#include "bank_rules.h"
#include "mercenary.h"
#include <string.h>

enum { FIRST_MOON=0, FIRST_SKILL=4, FIRST_RECORD=7, FIRST_CARGO=10,
       MEDICINE_PICKUP=13, ARTIFACT_PICKUP=14, ARTIFACT_DELIVERY=15 };

/* Fixed destinations are also excluded from starting-port selection. */
static uint8_t occupied(const STGame *g,uint8_t world){
    uint8_t i;
    if(st_fixed_quest_world(world) || world==g->current)return 1u;
    for(i=0;i<ST_CAMPAIGN_LOCATIONS;i++)
        if(g->campaign.locations[i]==world)return 1u;
    return 0u;
}
static uint8_t placement_roll(uint32_t *rng){
#if defined(ST_SUB2_REFERENCE) || defined(ST_RNG_LEGACY) || defined(ST_GENERATION_REFERENCE)
    uint32_t x=*rng;
    x^=x<<13; x^=x>>17; x^=x<<5;
    *rng=x;
    return (uint8_t)(1u+x%(ST_SYSTEMS-1u));
#else
    return (uint8_t)(1u+st_seed_roll(rng,ST_SYSTEMS-1u));
#endif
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
    uint8_t world,best=ST_EVENT_NO_LOCATION;
    uint32_t rng=0x85ebca6bUL;
    memset(&g->campaign_extra,0,sizeof(g->campaign_extra));
    g->campaign_extra.jarek_location=ST_EVENT_NO_LOCATION;
    rng=st_quest_init_seed(&g->galaxy,rng,1u);
#ifndef ST_QUEST_SCAN_REFERENCE
    best=st_quest_nearest_unused(g,ST_EVENT_GEMULON,ST_QUEST_SCAN_CAMPAIGN);
#endif
#if !defined(__SDCC) || defined(ST_QUEST_SCAN_REFERENCE)
    {
        uint8_t reference=ST_EVENT_NO_LOCATION;
        uint16_t upper=0u;
        for(world=1u;world<ST_SYSTEMS;world++){
            if(occupied(g,world))continue;
            if(st_quest_distance_improves(st_squared_distance(&g->galaxy.systems[world],
                                         &g->galaxy.systems[ST_EVENT_GEMULON]),&upper))reference=world;
        }
#ifdef ST_QUEST_SCAN_REFERENCE
        best=reference;
#else
        assert(best==reference);
#endif
    }
#endif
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
void st_campaign_wild_init(STGame *g) ST_GAME_BANKED {
    uint8_t w,attempt;
    uint32_t rng=0xc2b2ae35UL;
    memset(&g->wild,0,sizeof(g->wild));
    g->wild.location=ST_EVENT_NO_LOCATION;
    rng=st_quest_init_seed(&g->galaxy,rng,0u);
    if(!rng)rng=1u;
    for(attempt=0u;attempt<ST_SYSTEMS;attempt++){
        w=placement_roll(&rng);
        if(!occupied(g,w) && w!=g->campaign_extra.jarek_location && w!=g->campaign_extra.invasion_location){
            g->wild.location=w;return;
        }
    }
    for(w=1u;w<ST_SYSTEMS;w++)
        if(!occupied(g,w) && w!=g->campaign_extra.jarek_location && w!=g->campaign_extra.invasion_location){
            g->wild.location=w;return;
        }
}
uint8_t st_campaign_wild_valid(const STGame *g) ST_GAME_BANKED {
    uint8_t w=g->wild.location,i,skill,fives=0,eights=0,tens=0;
    if(g->wild.status>2u)return 0u;
    if(g->wild.status && w!=ST_EVENT_NO_LOCATION)return 0u;
    if(w!=ST_EVENT_NO_LOCATION){
        if(w>=ST_SYSTEMS || st_fixed_quest_world(w) || w==g->campaign_extra.jarek_location ||
           w==g->campaign_extra.invasion_location)return 0u;
        for(i=0u;i<ST_CAMPAIGN_LOCATIONS;i++)if(g->campaign.locations[i]==w)return 0u;
    }
    if(g->wild.status!=2u)return !g->wild.zeethibal[0] && !g->wild.zeethibal[1];
    for(i=0u;i<4u;i++){
        skill=st_mercenary_skill(g,ST_MERC_ZEETHIBAL,i);
        if(skill==5u)++fives;
        else if(skill==8u)++eights;
        else if(skill==10u)++tens;
    }
    return fives==2u && eights==1u && tens==1u;
}
uint8_t st_campaign_wild_armed(const STGame *g) ST_GAME_BANKED {
    uint8_t i;
    for(i=0u;i<ST_SLOTS;i++)if(g->weapon[i]>=1)return 1u; /* Beam laser or better. */
    return 0u;
}
static void unlock_zeethibal(STGame *g){
    uint8_t skills[4],i,first=0u,second;
    skills[0]=g->commander_pilot;skills[1]=g->commander_fighter;
    skills[2]=g->commander_trader;skills[3]=g->commander_engineer;
    for(i=1u;i<4u;i++)if(skills[i]<skills[first])first=i;
    second=first==0u ? 1u : 0u;
    for(i=0u;i<4u;i++)if(i!=first && skills[i]<skills[second])second=i;
    g->wild.zeethibal[0]=g->wild.zeethibal[1]=0x55u;
    /* Replace one nibble at a time, preserving the other skill. */
    if(first&1u)g->wild.zeethibal[first>>1]=(uint8_t)((g->wild.zeethibal[first>>1]&15u)|0xa0u);
    else g->wild.zeethibal[first>>1]=(uint8_t)((g->wild.zeethibal[first>>1]&0xf0u)|10u);
    if(second&1u)g->wild.zeethibal[second>>1]=(uint8_t)((g->wild.zeethibal[second>>1]&15u)|0x80u);
    else g->wild.zeethibal[second>>1]=(uint8_t)((g->wild.zeethibal[second>>1]&0xf0u)|8u);
}
/* Wild's original arrest formula: fine in 500-credit bands, +5% for Wild,
 * minimum 30 days, confiscation, forced ship sale when unable to pay.
 * The existing port's ship valuation and capped debt are used. */
void st_campaign_arrest_quote(const STGame *g,uint16_t inspection,STArrestQuote *quote) ST_GAME_BANKED {
    uint32_t w,share,fine;
    int32_t record=g->police_score;
    int32_t net=st_game_ship_tradein(g)+(int32_t)g->credits-(int32_t)g->debt+
                (g->campaign.moon_bought?500000L:0L);
    /* Wild can be arrested immediately after a trafficking fine. Preview
     * the impoundment, capped debt and record loss in the same order. */
    if(inspection){
        uint32_t room=g->credits+(ST_MAX_CREDITS-g->debt);
        net-=(int32_t)g->cost_basis[ST_GOOD_BLASTERS]+(int32_t)g->cost_basis[ST_GOOD_CRYSTALS];
        net-=(int32_t)(room<inspection?room:inspection);
        if(record>INT16_MIN)--record;
    }
    w=net>0 ? (uint32_t)net : 0UL;
    share=record<0 ? (uint32_t)(-record) : 0UL;
    if(share>80u)share=80u;
    fine=(1UL+(((w/100UL)*share+(w%100UL)*share/100UL)/500UL))*500UL;
    if(g->wild.status==1u)fine+=fine/20UL;
    quote->fine=fine+inspection;
    quote->days=record< -30 ? (uint16_t)(-record) : 30u;
}
void st_campaign_wild_arrest(STGame *g) ST_GAME_BANKED {
    STBank bank={0};
    STArrestQuote quote;
    uint32_t w,days;
    uint8_t i,refresh_market=0u;
    /* Also used when an ordinary criminal surrenders to an attacking patrol. */
    if(g->current==ST_EVENT_GEMULON && g->campaign_extra.invasion>=1u &&
       g->campaign_extra.invasion<ST_INVASION_FAILED &&
       (g->galaxy.systems[g->current].market.tech || g->galaxy.systems[g->current].market.politics))
        refresh_market=1u;
    /* Any inspection has already been charged by inspect(). */
    st_campaign_arrest_quote(g,0u,&quote);
    g->cargo[ST_GOOD_BLASTERS]=g->cargo[ST_GOOD_CRYSTALS]=0u;
    g->cost_basis[ST_GOOD_BLASTERS]=g->cost_basis[ST_GOOD_CRYSTALS]=0u;
    g->services.insurance=0u;g->services.no_claim=0u;
    g->services.crew_roles=0u;
    g->mercenaries.aboard[0]=g->mercenaries.aboard[1]=0u;
    if(g->campaign.medicine==1u){
        g->campaign.medicine=2u;
        g->campaign.locations[MEDICINE_PICKUP]=ST_EVENT_NO_LOCATION;
    }
    if(g->campaign_extra.jarek==1u)g->campaign_extra.jarek=0u;
    /* A reactor-only arrest must not undo completed Wild/Zeethibal progress. */
    if(g->wild.status==1u){g->wild.status=0u;g->port_news|=ST_PORT_NEWS_BIT(ST_PORT_WILD_ARREST);}
    if(st_reactor_active(g))g->cargo_quests.reactor=0u;
    /* Palm Arrested() calls market-only Arrival(), not Travel()'s
     * normal arrival repair, refueling and tribble processing. The port
     * already updated the destination market when the voyage began. */
    g->cargo_quests.arrival_pending=0u;
    g->marie_pending=0u;
    if(g->credits<quote.fine){
        /* Encounter.c: CurrentShipPrice(true), including legal cargo.
         * Forced sale uses the insured hull value even with tribbles. */
        int32_t value=st_game_ship_without_cargo(g,1u);
        for(i=0u;i<ST_GOODS;i++)value+=(int32_t)g->cost_basis[i];
        if(value>0){
            w=(uint32_t)value;
            g->credits=w>ST_MAX_CREDITS-g->credits ? ST_MAX_CREDITS : g->credits+w;
        }
        st_tribbles_set(g,0u);
        st_scarab_ship_replaced(g);
        g->ship_type=0u;g->hull=st_shiptypes[0].hull_strength;g->fuel=st_shiptypes[0].fuel_tanks;
        memset(g->cargo,0,sizeof(g->cargo));memset(g->cost_basis,0,sizeof(g->cost_basis));
        for(i=0u;i<ST_SLOTS;i++){
            g->weapon[i]=g->shield[i]=g->gadget[i]=-1;
            g->shield_strength[i]=0u;
        }
        g->services.escape_pod=0u;
    }
    g->credits=g->credits>=quote.fine ? g->credits-quote.fine : 0UL;
    st_game_set_police_score(g,-5);
    st_crew_refresh(g);
    days=(uint32_t)g->days+quote.days;g->days=(uint16_t)(days>65535UL?65535UL:days);
    /* Other original timed quests advance while imprisoned. */
    for(i=0u;i<7u;i++)st_campaign_advance(g);
    g->experiment_news=0u;g->marie_pending=0u;
    st_experiment_advance(g,quote.days);
    if(refresh_market && g->campaign_extra.invasion==ST_INVASION_FAILED)st_game_quotes(g);
    bank.credits=g->credits;bank.debt=g->debt;
    (void)st_bank_repay(&bank,bank.credits);
    for(days=quote.days;days && bank.debt;days--){
        (void)st_bank_interest(&bank);
        if(bank.debt>=ST_MAX_CREDITS){bank.debt=ST_MAX_CREDITS;break;}
    }
    g->credits=bank.credits;g->debt=bank.debt;g->news_paid=0u;
    memset(&g->encounter,0,sizeof(g->encounter));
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
    rng=st_quest_init_seed(&g->galaxy,rng,0u);
    if(!rng)rng=1u;
    g->campaign.locations[ARTIFACT_DELIVERY]=place(g,&rng,1u);
    for(i=0;i<ARTIFACT_DELIVERY;i++){
        if(i==ARTIFACT_PICKUP && g->campaign.locations[ARTIFACT_DELIVERY]==ST_EVENT_NO_LOCATION)
            continue;
        g->campaign.locations[i]=place(g,&rng,0u);
    }
    st_campaign_expand(g);
    st_campaign_wild_init(g);
}
/* Traveler.c: award only below Normal, at a starting world without a
 * special event. The port reserves fixed quest destinations up front and
 * its random event placement already excludes the starting world. */
void st_campaign_lottery_init(STGame *g) ST_GAME_BANKED {
    g->lottery_location=g->difficulty<2u && !st_fixed_quest_world(g->current) ?
        g->current : ST_EVENT_NO_LOCATION;
}
uint8_t st_campaign_valid(const STGame *g) ST_GAME_BANKED {
    uint8_t i,j,w;
    if(g->lottery_location!=ST_EVENT_NO_LOCATION &&
       (g->lottery_location>=ST_SYSTEMS || st_fixed_quest_world(g->lottery_location)))return 0u;
    if(g->campaign.moon_bought>1u || g->campaign.medicine>2u || g->campaign.artifact>1u)
        return 0u;
    for(i=0;i<ST_CAMPAIGN_LOCATIONS;i++){
        w=g->campaign.locations[i];
        if(w==ST_EVENT_NO_LOCATION)continue;
        if(w>=ST_SYSTEMS || st_fixed_quest_world(w))return 0u;
        for(j=0;j<i;j++)if(g->campaign.locations[j]==w)return 0u;
    }
    if(g->campaign_extra.jarek>2u || g->campaign_extra.invasion>ST_INVASION_ACKNOWLEDGED)return 0u;
    if((g->campaign_extra.jarek && g->campaign_extra.jarek_location!=ST_EVENT_NO_LOCATION) ||
       (g->campaign_extra.invasion && g->campaign_extra.invasion_location!=ST_EVENT_NO_LOCATION))return 0u;
    w=g->campaign_extra.jarek_location;
    if(w!=ST_EVENT_NO_LOCATION){
        if(w>=ST_SYSTEMS || st_fixed_quest_world(w) || w==g->campaign_extra.invasion_location)return 0u;
        for(i=0;i<ST_CAMPAIGN_LOCATIONS;i++)if(g->campaign.locations[i]==w)return 0u;
    }
    w=g->campaign_extra.invasion_location;
    if(w!=ST_EVENT_NO_LOCATION){
        if(w>=ST_SYSTEMS || st_fixed_quest_world(w) ||
           st_travel_distance(&g->galaxy.systems[w],&g->galaxy.systems[ST_EVENT_GEMULON])<70u)return 0u;
        for(i=0;i<ST_CAMPAIGN_LOCATIONS;i++)if(g->campaign.locations[i]==w)return 0u;
    }
    /* Current-format active antidote missions retain their original pickup.
     * Completed/confiscated missions must not make a second reward possible. */
    if((g->campaign.medicine==1u && g->campaign.locations[MEDICINE_PICKUP]==ST_EVENT_NO_LOCATION) ||
       (g->campaign.medicine==2u && g->campaign.locations[MEDICINE_PICKUP]!=ST_EVENT_NO_LOCATION))return 0u;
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
         g->campaign_extra.invasion==ST_INVASION_REWARD)+(g->wild.status==1u)+
        (st_reactor_active(g) || g->cargo_quests.reactor==ST_REACTOR_REWARD)+
        (st_tribbles(g)!=0u)+st_boss_open_quests(g)+
        /* Palm QuestEvent.c: the last legal experiment day is displayed,
         * but no longer counted against the offer limit. */
        (g->experiment_status>=1u && g->experiment_status<ST_EX_FAILED-1u));
}
uint8_t st_campaign_event(const STGame *g) ST_GAME_BANKED {
    uint8_t i;
    if(g->game_over || g->encounter.active || g->current>=ST_SYSTEMS)return ST_EVENT_NONE;
    if(g->current==ST_EVENT_KRAVAT && g->wild.status==1u)return ST_EVENT_WILD_DELIVERY;
    if(g->current==g->wild.location && !g->wild.status && g->police_score< -5 && st_campaign_open_quests(g)<=3u)
        return ST_EVENT_WILD_PICKUP;
    if(g->current==ST_EVENT_UTOPIA && g->campaign.moon_bought)return ST_EVENT_MOON_CLAIM;
    if(g->current==ST_EVENT_JAPORI && g->campaign.medicine==1u)return ST_EVENT_MEDICINE_DELIVERY;
    if(g->current==ST_EVENT_DEVIDIA && g->campaign_extra.jarek==1u)return ST_EVENT_JAREK_DELIVERY;
    if(g->current==ST_EVENT_GEMULON){
        i=g->campaign_extra.invasion;
        if(i>=1u && i<ST_INVASION_FAILED)return ST_EVENT_INVASION_RESCUED;
        if(i==ST_INVASION_FAILED)return ST_EVENT_INVASION_FAILED;
        if(i==ST_INVASION_REWARD)return ST_EVENT_COMPACTOR;
    }
    if(g->current==g->lottery_location && g->difficulty<2u)return ST_EVENT_LOTTERY;
    i=st_boss_event(g);
    if(i)return i;
    i=st_experiment_event(g);
    if(i)return i;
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
static uint32_t offer_price(uint8_t event){
    switch(event){
        case ST_EVENT_MOON_SALE:return ST_EVENT_MOON_PRICE;
        case ST_EVENT_SKILL:return ST_EVENT_SKILL_PRICE;
        case ST_EVENT_ERASE_RECORD:return ST_EVENT_RECORD_PRICE;
        case ST_EVENT_CARGO:return ST_EVENT_CARGO_PRICE;
        default:return 0u;
    }
}
static uint8_t compactor_slot(const STGame *g){
    uint8_t i;
    for(i=0u;i<st_shiptypes[g->ship_type].gadget_slots;i++)if(g->gadget[i]<0)return i;
    return ST_SLOTS;
}
uint8_t st_campaign_accept_status(const STGame *g,uint8_t event) ST_GAME_BANKED {
    uint32_t price;
    if(event>=ST_EVENT_REACTOR_PICKUP && event<=ST_EVENT_TRIBBLE_SELL)
        return st_cargo_quest_accept_status(g,event);
    if(event==ST_EVENT_LIGHTNING_SHIELD && st_lightning_shield_slot(g)==ST_SLOTS)
        return ST_TRADE_NO_SLOT;
    if(event==ST_EVENT_JAREK_PICKUP || event==ST_EVENT_WILD_PICKUP){
        if(st_crew_occupied_berths(g)>=st_crew_capacity(g->ship_type))return ST_TRADE_NO_SLOT;
        if(event==ST_EVENT_WILD_PICKUP &&
           (!st_campaign_wild_armed(g) || st_reactor_active(g)))return ST_TRADE_UNAVAILABLE;
    }else if(event==ST_EVENT_MEDICINE_PICKUP &&
             st_game_cargo_bays(g)<st_game_hold(g)+ST_EVENT_MEDICINE_BAYS)return ST_TRADE_NO_SPACE;
    if(event==ST_EVENT_COMPACTOR && compactor_slot(g)==ST_SLOTS)return ST_TRADE_NO_SLOT;
    price=offer_price(event);
    if(price && st_game_spendable(g)<price)return ST_TRADE_NO_FUNDS;
    return ST_TRADE_OK;
}
uint8_t st_campaign_accept(STGame *g) ST_GAME_BANKED {
    uint8_t event=st_campaign_event(g),i,good,slot=ST_SLOTS,status;
    uint32_t price;
    if(event==ST_EVENT_LOTTERY){
        /* Global.c: LOTTERYWINNER has a price of -1000. No wager or RNG. */
        if(g->credits>ST_MAX_CREDITS-ST_EVENT_LOTTERY_REWARD)g->credits=ST_MAX_CREDITS;
        else g->credits+=ST_EVENT_LOTTERY_REWARD;
        g->lottery_location=ST_EVENT_NO_LOCATION;
        return ST_TRADE_OK;
    }
    if(event>=ST_EVENT_EXPERIMENT_OFFER)return st_experiment_accept(g,event);
    if(event>=ST_EVENT_MONSTER_OFFER)return st_boss_accept(g,event);
    if(event>=ST_EVENT_REACTOR_PICKUP)return st_cargo_quest_accept(g,event);
    status=st_campaign_accept_status(g,event);
    if(status!=ST_TRADE_OK)return status;
    switch(event){
        case ST_EVENT_WILD_PICKUP:
            g->wild.location=ST_EVENT_NO_LOCATION;g->wild.status=1u;
            return ST_TRADE_OK;
        case ST_EVENT_WILD_DELIVERY:
            st_news_note_local(g,event);
            g->wild.status=2u;unlock_zeethibal(g);
            if(g->police_score<0)st_game_set_police_score(g,0);
            return ST_TRADE_OK;
        case ST_EVENT_MOON_SALE:case ST_EVENT_SKILL:
        case ST_EVENT_ERASE_RECORD:case ST_EVENT_CARGO:
        case ST_EVENT_MEDICINE_PICKUP:
        case ST_EVENT_JAREK_PICKUP:
            break;
        case ST_EVENT_COMPACTOR:
            slot=compactor_slot(g);
            break;
        case ST_EVENT_MEDICINE_DELIVERY:case ST_EVENT_ARTIFACT_PICKUP:
        case ST_EVENT_ARTIFACT_DELIVERY:case ST_EVENT_JAREK_DELIVERY:
        case ST_EVENT_INVASION_WARNING:case ST_EVENT_INVASION_RESCUED:
        case ST_EVENT_INVASION_FAILED:break;
        default:return ST_TRADE_UNAVAILABLE; /* Moon claim is a ranked ending. */
    }
    price=offer_price(event);
    g->credits-=price;
    st_news_note_local(g,event);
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
        case ST_EVENT_MEDICINE_PICKUP:
            /* Hide the offer while carrying the antidote, but remember it
             * for a retry if the cargo is lost in an escape-pod rescue. */
            g->campaign.medicine=1u;return ST_TRADE_OK;
        case ST_EVENT_MEDICINE_DELIVERY:
            g->campaign.medicine=2u;
            g->campaign.locations[MEDICINE_PICKUP]=ST_EVENT_NO_LOCATION;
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
    g->marie_pending=0u;
    /* Preserve the original pickup so a rescued pilot can retry. */
    if(g->campaign.medicine==1u)g->campaign.medicine=0u;
    g->campaign.artifact=0u;
    if(g->campaign_extra.jarek==1u)g->campaign_extra.jarek=0u;
    st_cargo_quests_lost(g);
    if(g->wild.status==1u){
        g->wild.status=0u;g->port_news|=ST_PORT_NEWS_BIT(ST_PORT_WILD_ARREST);
        st_game_set_police_score(g,g->police_score<INT16_MIN+4 ? INT16_MIN : (int16_t)(g->police_score-4));
    }
}
