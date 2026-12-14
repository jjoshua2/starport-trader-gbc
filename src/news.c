/* Adapted from Space Trader 1.2.2 Src/SystemInfoEvent.c and Src/Math.c.
 * Copyright (C) 2000-2005 Pieter Spronck. GPL-2.0-or-later.
 * The regional story probability and paid-per-arrival rule are unchanged.
 * Scripted event history and canned headline selection follow the Palm
 * newspaper. No trading price predictions are generated.
 */
#ifdef __SDCC
#pragma bank 12
#endif
#include "news.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "scenario_rules.h"
#endif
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
/* Keep the exact single-story path for NEWS_ROW=0 and the host oracle.
 * The paired collector is a separate page-publication optimization. */
#if (!defined(__SDCC) || defined(ST_NEWS_ROW_PREVIEW)) && !defined(ST_NEWS_PAIR_REFERENCE)
#define ST_NEWS_PAIR_ENABLED 1
#else
#define ST_NEWS_PAIR_ENABLED 0
#endif
#if ST_NEWS_PAIR_ENABLED
typedef struct {
    STNewsStory *out;
    uint8_t index,remaining;
} STNewsQuery;
/* Stop only when the requested consecutive records have been filled.
 * For one record this has exactly the original early-return semantics.
 * A two-record request continues the SAME RNG and regional traversal. */
static uint8_t emit(STNewsQuery *query,uint8_t world,uint8_t kind,uint8_t prefix){
    STNewsStory *out;
    if(query->index){--query->index;return 0u;}
    out=query->out;
    out->world=world;out->kind=kind;out->prefix=prefix;
    if(!--query->remaining)return 1u;
    ++query->out;
    return 0u;
}
#define NEWS_EMIT(world,kind,prefix) emit(&query,world,kind,prefix)
#define NEWS_DONE count
#else
static uint8_t emit(uint8_t *index,STNewsStory *out,uint8_t world,uint8_t kind,uint8_t prefix){
    if(*index){--*index;return 0u;}
    out->world=world;out->kind=kind;out->prefix=prefix;
    return 1u;
}
#define NEWS_EMIT(world,kind,prefix) emit(&index,out,world,kind,prefix)
#define NEWS_DONE 1u
#endif
static uint32_t local_flags(const STGame *g,uint8_t event){
    switch(event){
        case ST_EVENT_MEDICINE_DELIVERY:return ST_PORT_NEWS_BIT(ST_PORT_MEDICINE_DELIVERY);
        case ST_EVENT_MEDICINE_PICKUP:return ST_PORT_NEWS_BIT(ST_PORT_JAPORI);
        case ST_EVENT_ARTIFACT_DELIVERY:return ST_PORT_NEWS_BIT(ST_PORT_ARTIFACT);
        case ST_EVENT_JAREK_DELIVERY:return ST_PORT_NEWS_BIT(ST_PORT_JAREK);
        case ST_EVENT_WILD_DELIVERY:return ST_PORT_NEWS_BIT(ST_PORT_WILD);
        case ST_EVENT_INVASION_RESCUED:return ST_PORT_NEWS_BIT(ST_PORT_GEMULON_RESCUED);
        case ST_EVENT_INVASION_FAILED:return ST_PORT_NEWS_BIT(ST_PORT_GEMULON_FAILED);
        case ST_EVENT_INVASION_WARNING:return ST_PORT_NEWS_BIT(ST_PORT_INVASION);
        case ST_EVENT_DRAGONFLY_OFFER:return ST_PORT_NEWS_BIT(ST_PORT_DRAGONFLY_OFFER);
        case ST_EVENT_DRAGONFLY_CLUE:
            if(g->dragonfly_status>=1u && g->dragonfly_status<=3u)
                return ST_PORT_NEWS_BIT(ST_PORT_DRAGONFLY_OFFER+g->dragonfly_status);
            return 0u;
        case ST_EVENT_MONSTER_REWARD:return ST_PORT_NEWS_BIT(ST_PORT_MONSTER_REWARD);
        case ST_EVENT_DRAGONFLY_REWARD:return ST_PORT_NEWS_BIT(ST_PORT_DRAGONFLY_REWARD);
        case ST_EVENT_SCARAB_OFFER:return ST_PORT_NEWS_BIT(ST_PORT_SCARAB_OFFER);
        case ST_EVENT_SCARAB_DESTROYED:return ST_PORT_NEWS_BIT(ST_PORT_SCARAB_DESTROYED);
        case ST_EVENT_EXPERIMENT_STOP:return ST_PORT_NEWS_BIT(ST_PORT_EXPERIMENT_STOP);
        case ST_EVENT_EXPERIMENT_FAILED:return ST_PORT_NEWS_BIT(ST_PORT_EXPERIMENT_FAILED);
        default:return 0u;
    }
}
void st_news_note_local(STGame *g,uint8_t event) ST_GAME_BANKED {
    g->port_news|=local_flags(g,event);
}
#if ST_NEWS_PAIR_ENABLED
static uint8_t collect_stories(const STGame *g,uint8_t index,STNewsStory *out,uint8_t count){
    STNewsQuery query;
#else
uint8_t st_news_story(const STGame *g,uint8_t index,STNewsStory *out) ST_GAME_BANKED {
#endif
    uint16_t seed=g->days ? g->days : (uint16_t)362436069UL;
    uint8_t i,kind,prefix,real_news=0u,seen=0u;
    uint32_t flags;
    uint8_t threshold=(uint8_t)((50u/ST_TECH_LEVELS)*g->galaxy.systems[g->current].market.tech+
        10u*(5u-g->difficulty));
    /* Local scripted headlines from SystemInfoEvent.c, derived from the
     * current quest state. Hide the stolen-ship offer when the player
     * cannot accept it (the documented Android correction). */
#if ST_NEWS_PAIR_ENABLED
    query.out=out;query.index=index;query.remaining=count;
#endif
    kind=st_campaign_event(g);
    flags=g->port_news|local_flags(g,kind);
    for(i=0u;i<4u;i++)if(flags&ST_PORT_NEWS_BIT(ST_PORT_DRAGONFLY_OFFER+i)){
        if(NEWS_EMIT(g->current,ST_NEWS_DRAGONFLY,i))return NEWS_DONE;
    }
    if(g->current==ST_BOSS_ZALKON && g->dragonfly_status==4u)
        if(NEWS_EMIT(g->current,ST_NEWS_DRAGONFLY,4u))return NEWS_DONE;
    if(g->current==ST_BOSS_ACAMAR && g->monster_status==1u)
        if(NEWS_EMIT(g->current,ST_NEWS_MONSTER,0u))return NEWS_DONE;
    if(flags&ST_PORT_NEWS_BIT(ST_PORT_MONSTER_REWARD))
        if(NEWS_EMIT(g->current,ST_NEWS_BOSS_WIN,0u))return NEWS_DONE;
    if(flags&ST_PORT_NEWS_BIT(ST_PORT_DRAGONFLY_REWARD))
        if(NEWS_EMIT(g->current,ST_NEWS_BOSS_WIN,1u))return NEWS_DONE;
    if(flags&ST_PORT_NEWS_BIT(ST_PORT_SCARAB_OFFER))
        if(NEWS_EMIT(g->current,ST_NEWS_SCARAB,0u))return NEWS_DONE;
    if(g->current==g->scarab_exit && g->scarab_status==ST_SCARAB_HUNT)
        if(NEWS_EMIT(g->current,ST_NEWS_SCARAB,1u))return NEWS_DONE;
    if(flags&ST_PORT_NEWS_BIT(ST_PORT_SCARAB_DESTROYED))
        if(NEWS_EMIT(g->current,ST_NEWS_SCARAB,2u))return NEWS_DONE;
    if(flags&ST_PORT_NEWS_BIT(ST_PORT_EXPERIMENT_STOP))
        if(NEWS_EMIT(g->current,ST_NEWS_EXPERIMENT,0u))return NEWS_DONE;
    if(flags&ST_PORT_NEWS_BIT(ST_PORT_EXPERIMENT_FAILED))
        if(NEWS_EMIT(g->current,ST_NEWS_EXPERIMENT,1u))return NEWS_DONE;
    /* Traveler.c adds EXPERIMENTPERFORMED on expiry; this is distinct
     * from Daled's local EXPERIMENTNOTSTOPPED story. */
    if(g->experiment_news&ST_EX_NEWS_FAILURE)
        if(NEWS_EMIT(g->current,ST_NEWS_EXPERIMENT,3u))return NEWS_DONE;
    if(g->experiment_news&ST_EX_NEWS_JUMP){
        if(NEWS_EMIT(g->current,ST_NEWS_EXPERIMENT,2u))return NEWS_DONE;
    }
    for(i=0u;i<6u;i++)if(g->rare_news&(1u<<i)){
        if(NEWS_EMIT(g->current,ST_NEWS_CAPTAIN,i))return NEWS_DONE;
    }
    if(g->current==ST_EVENT_GEMULON && (g->campaign_extra.invasion==ST_INVASION_FAILED ||
       g->campaign_extra.invasion==ST_INVASION_ACKNOWLEDGED))
        flags|=ST_PORT_NEWS_BIT(ST_PORT_GEMULON_FAILED);
    for(i=0u;i<ST_PORT_LITTER;i++)if(flags&ST_PORT_NEWS_BIT(i))
        if(NEWS_EMIT(g->current,ST_NEWS_EVENT,i))return NEWS_DONE;
    kind=g->galaxy.systems[g->current].market.status;
    if(kind && kind<=7u){
        if(NEWS_EMIT(g->current,kind,0u))return NEWS_DONE;
    }
    if(g->police_score<=-30 || g->police_score>=75){
        kind=g->police_score<=-30 ? ST_NEWS_VILLAIN : ST_NEWS_HERO;
        prefix=(uint8_t)roll(&seed,kind==ST_NEWS_VILLAIN ? 4u : 3u);
        if(NEWS_EMIT(g->current,kind,prefix))return NEWS_DONE;
    }
    if(flags&ST_PORT_NEWS_BIT(ST_PORT_LITTER))
        if(NEWS_EMIT(g->current,ST_NEWS_EVENT,ST_PORT_LITTER))return NEWS_DONE;
#if !defined(ST_NEWS_SCAN_REFERENCE) && (!defined(__SDCC) || defined(ST_NEWS_SCAN_PREVIEW))
    {
    /* As with the galactic map, resolve the directed exit and bounding
     * box once. Newspaper range is the ship's BASE tank, not live fuel
     * or equipment bonuses. Keep original world order and RNG calls. */
    const STSystem *home=&g->galaxy.systems[g->current];
    const STSystem *world=g->galaxy.systems;
    uint8_t fuel=st_shiptypes[g->ship_type].fuel_tanks,exit=ST_SYSTEMS;
#ifdef ST_ACHIEVEMENT_REVIEW
    uint8_t reverse=ST_SYSTEMS;
#endif
    uint8_t xlo=home->x>=fuel?(uint8_t)(home->x-fuel):0u;
    uint8_t ylo=home->y>=fuel?(uint8_t)(home->y-fuel):0u;
    uint16_t limit=(uint16_t)home->x+fuel;
    uint8_t xhi=limit>255u?255u:(uint8_t)limit,yhi;
    limit=(uint16_t)home->y+fuel;
    yhi=limit>255u?255u:(uint8_t)limit;
    for(i=0u;i<ST_WORMHOLES;i++)if(g->galaxy.wormholes[i]==g->current){
        exit=g->galaxy.wormholes[i+1u==ST_WORMHOLES?0u:i+1u];
#ifdef ST_ACHIEVEMENT_REVIEW
        if(g->galaxy.scenario==ST_RULE_NETWORK)reverse=g->galaxy.wormholes[i?i-1u:ST_WORMHOLES-1u];
#endif
        break;
    }
    for(i=0u;i<ST_SYSTEMS;i++,world++){
        if(i==g->current)continue;
        if(i!=exit &&
#ifdef ST_ACHIEVEMENT_REVIEW
           i!=reverse &&
#endif
           (world->x<xlo || world->x>xhi ||
           world->y<ylo || world->y>yhi ||
           !st_within_travel_range(home,world,fuel)))continue;
        kind=world->market.status;
#else
    for(i=0u;i<ST_SYSTEMS;i++){
        if(i==g->current)continue;
        kind=g->galaxy.systems[i].market.status;
        if(!st_is_wormhole_route(&g->galaxy,g->current,i) &&
           !st_within_travel_range(&g->galaxy.systems[g->current],
              &g->galaxy.systems[i],st_shiptypes[g->ship_type].fuel_tanks))continue;
#endif
        if(is_moon_sale(g,i)){
            if(NEWS_EMIT(i,ST_NEWS_MOON,0u))return NEWS_DONE;
        }
        if(st_tribble_buyer_at(g,i)){
            if(NEWS_EMIT(i,ST_NEWS_TRIBBLE_BUYER,0u))return NEWS_DONE;
        }
        if(kind && kind<=7u && roll(&seed,100u)<=threshold){
            prefix=(uint8_t)roll(&seed,6u);
            if(NEWS_EMIT(i,kind,prefix))return NEWS_DONE;
            real_news=1u;
        }
    }
#if !defined(ST_NEWS_SCAN_REFERENCE) && (!defined(__SDCC) || defined(ST_NEWS_SCAN_PREVIEW))
    }
#endif
    /* The Palm fallback draws a fresh loop bound each iteration and a
     * separate story roll. Skip duplicates; paginate instead of clipping. */
    if(!real_news){
        for(i=0u;i<=roll(&seed,4u);i++){
            prefix=(uint8_t)roll(&seed,4u);
            if(seen&(1u<<prefix))continue;
            seen|=(uint8_t)(1u<<prefix);
            if(NEWS_EMIT(g->current,ST_NEWS_CANNED,prefix))return NEWS_DONE;
        }
    }
#if ST_NEWS_PAIR_ENABLED
    return (uint8_t)(count-query.remaining);
}
uint8_t st_news_story(const STGame *g,uint8_t index,STNewsStory *out) ST_GAME_BANKED {
    return collect_stories(g,index,out,1u);
}
/* Return 0, 1 or 2 initialized entries; no cache or saved state. */
uint8_t st_news_story_pair(const STGame *g,uint8_t index,STNewsStory out[2]) ST_GAME_BANKED {
    return collect_stories(g,index,out,2u);
}
#else
    return 0u;
}
#endif
#undef NEWS_EMIT
#undef NEWS_DONE
#undef ST_NEWS_PAIR_ENABLED
uint8_t st_news_buy_status(const STGame *g) ST_GAME_BANKED {
    uint32_t cost=(uint32_t)g->difficulty+1u;
    if(g->game_over || g->encounter.active)return ST_TRADE_UNAVAILABLE;
    if(g->news_paid)return ST_TRADE_OK;
    if(st_game_spendable(g)<cost)
        return ST_TRADE_NO_FUNDS;
    return ST_TRADE_OK;
}
uint8_t st_news_buy(STGame *g) ST_GAME_BANKED {
    uint8_t status=st_news_buy_status(g);
    if(status!=ST_TRADE_OK || g->news_paid)return status;
    st_news_note_local(g,st_campaign_event(g));
    g->credits-=(uint32_t)g->difficulty+1u;g->news_paid=1u;
    return ST_TRADE_OK;
}
