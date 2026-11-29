/* Adapted from Space Trader 1.2.2 Src/SystemInfoEvent.c and Src/Math.c.
 * Copyright (C) 2000-2005 Pieter Spronck. GPL-2.0-or-later.
 * The regional story probability and paid-per-arrival rule are unchanged.
 * Original scripted quest/rare-encounter articles and canned headlines remain
 * to be ported. No trading price predictions are generated.
 */
#ifdef __SDCC
#pragma bank 12
#endif
#include "news.h"
#include "cargo_quests.h"
#include "boss_quests.h"
#include "campaign.h"
#include "experiment.h"

/* Original Rand() returns UInt16, so only the low SeedY word survives.
 * Keep this entirely independent of galaxy/trade randomness. */
static uint16_t roll(uint16_t *seed,uint8_t n){
    *seed=(uint16_t)((uint32_t)*seed*30903UL);
    return (uint16_t)(*seed%n);
}
static uint8_t is_moon_sale(const STGame *g,uint8_t world){
    uint8_t i;
    for(i=0;i<4u;i++)if(g->campaign.locations[i]==world)return 1u;
    return 0u;
}
static uint8_t emit(uint8_t *index,STNewsStory *out,uint8_t world,uint8_t kind,uint8_t prefix){
    if(*index){--*index;return 0u;}
    out->world=world;out->kind=kind;out->prefix=prefix;
    return 1u;
}
uint8_t st_news_story(const STGame *g,uint8_t index,STNewsStory *out) ST_GAME_BANKED {
    uint16_t seed=g->days ? g->days : (uint16_t)362436069UL;
    uint8_t i,kind,prefix,original=index,shown=0u;
    uint8_t threshold=(uint8_t)((50u/ST_TECH_LEVELS)*g->galaxy.systems[g->current].market.tech+
        10u*(5u-g->difficulty));
    /* Local scripted headlines from SystemInfoEvent.c, derived from the
     * current quest state. Hide the stolen-ship offer when the player
     * cannot accept it (the documented Android correction). */
    kind=st_campaign_event(g);
    if(kind==ST_EVENT_DRAGONFLY_OFFER || kind==ST_EVENT_DRAGONFLY_CLUE ||
       (g->current==ST_BOSS_ZALKON && g->dragonfly_status==4u)){
        prefix=kind==ST_EVENT_DRAGONFLY_OFFER?0u:g->dragonfly_status;
        if(emit(&index,out,g->current,ST_NEWS_DRAGONFLY,prefix))return 1u;
        shown=1u;
    }
    if(g->current==ST_BOSS_ACAMAR && g->monster_status==1u){
        if(emit(&index,out,g->current,ST_NEWS_MONSTER,0u))return 1u;
        shown=1u;
    }
    if(kind==ST_EVENT_MONSTER_REWARD || kind==ST_EVENT_DRAGONFLY_REWARD){
        if(emit(&index,out,g->current,ST_NEWS_BOSS_WIN,kind==ST_EVENT_MONSTER_REWARD?0u:1u))return 1u;
        shown=1u;
    }
    if(kind==ST_EVENT_SCARAB_OFFER ||
       (g->current==g->scarab_exit && g->scarab_status==ST_SCARAB_HUNT) ||
       kind==ST_EVENT_SCARAB_DESTROYED){
        prefix=kind==ST_EVENT_SCARAB_OFFER?0u:kind==ST_EVENT_SCARAB_DESTROYED?2u:1u;
        if(emit(&index,out,g->current,ST_NEWS_SCARAB,prefix))return 1u;
        shown=1u;
    }
    if(kind==ST_EVENT_EXPERIMENT_STOP ||
       kind==ST_EVENT_EXPERIMENT_FAILED || (g->experiment_news&ST_EX_NEWS_FAILURE)){
        prefix=kind==ST_EVENT_EXPERIMENT_STOP?0u:1u;
        if(emit(&index,out,g->current,ST_NEWS_EXPERIMENT,prefix))return 1u;
        shown=1u;
    }
    if(g->experiment_news&ST_EX_NEWS_JUMP){
        if(emit(&index,out,g->current,ST_NEWS_EXPERIMENT,2u))return 1u;
        shown=1u;
    }
    if(g->experiment_news&ST_EX_NEWS_RIP){
        if(emit(&index,out,g->current,ST_NEWS_EXPERIMENT,3u))return 1u;
        shown=1u;
    }
    for(i=0u;i<6u;i++)if(g->rare_news&(1u<<i)){
        if(emit(&index,out,g->current,ST_NEWS_CAPTAIN,i))return 1u;
        shown=1u;
    }
    kind=g->galaxy.systems[g->current].market.status;
    if(kind && kind<=7u){
        if(emit(&index,out,g->current,kind,0u))return 1u;
        shown=1u;
    }
    if(g->police_score<=-30 || g->police_score>=75){
        kind=g->police_score<=-30 ? ST_NEWS_VILLAIN : ST_NEWS_HERO;
        prefix=(uint8_t)roll(&seed,kind==ST_NEWS_VILLAIN ? 4u : 3u);
        if(emit(&index,out,g->current,kind,prefix))return 1u;
        shown=1u;
    }
    for(i=0u;i<ST_SYSTEMS;i++){
        if(i==g->current)continue;
        kind=g->galaxy.systems[i].market.status;
        if(!st_is_wormhole_route(&g->galaxy,g->current,i) &&
           !st_within_travel_range(&g->galaxy.systems[g->current],
              &g->galaxy.systems[i],st_shiptypes[g->ship_type].fuel_tanks))continue;
        if(is_moon_sale(g,i)){
            if(emit(&index,out,i,ST_NEWS_MOON,0u))return 1u;
            shown=1u;
        }
        if(st_tribble_buyer_at(g,i)){
            if(emit(&index,out,i,ST_NEWS_TRIBBLE_BUYER,0u))return 1u;
            shown=1u;
        }
        if(kind && kind<=7u && roll(&seed,100u)<=threshold){
            prefix=(uint8_t)roll(&seed,6u);
            if(emit(&index,out,i,kind,prefix))return 1u;
            shown=1u;
        }
    }
    if(!shown && !original){
        out->world=g->current;out->kind=ST_NEWS_QUIET;out->prefix=0u;
        return 1u;
    }
    return 0u;
}
uint8_t st_news_buy(STGame *g) ST_GAME_BANKED {
    uint32_t cost=(uint32_t)g->difficulty+1u;
    if(g->game_over || g->encounter.active)return ST_TRADE_UNAVAILABLE;
    if(g->news_paid)return ST_TRADE_OK;
    if(g->credits<cost || g->credits-cost<st_game_next_service_cost(g))
        return ST_TRADE_NO_FUNDS;
    g->credits-=cost;g->news_paid=1u;
    return ST_TRADE_OK;
}
