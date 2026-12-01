/* Adapted from Pieter Spronck, Space Trader 1.2.2 Traveler.c,
 * SpecialEvent.c, QuestEvent.c, WarpFormEvent.c. GPL-2.0-or-later.
 */
#ifdef __SDCC
#pragma bank 14
#endif
#include "experiment.h"
#include "news.h"
#include "campaign.h"
#ifndef __SDCC
#include <assert.h>
#endif

static uint8_t reserved(const STGame *g,uint8_t w){
    uint8_t i;
    switch(w){
        case 0:case 6:case 17:case 22:case 32:case 41:case 50:
        case 59:case 67:case 82:case 109:case 118:return 1u;
    }
    if(w==g->campaign_extra.jarek_location || w==g->campaign_extra.invasion_location ||
       w==g->wild.location || w==g->lottery_location || w==g->monster_offer ||
       w==g->dragonfly_offer || w==g->scarab_offer || w==g->scarab_exit)return 1u;
    for(i=0u;i<ST_CAMPAIGN_LOCATIONS;i++)if(w==g->campaign.locations[i])return 1u;
    for(i=0u;i<ST_CARGO_QUEST_LOCATIONS;i++)if(w==g->cargo_quests.locations[i])return 1u;
    return 0u;
}
void st_experiment_init(STGame *g) ST_GAME_BANKED {
    uint8_t best=ST_EVENT_NO_LOCATION;
    g->experiment_offer=ST_EVENT_NO_LOCATION;g->experiment_status=0u;
    g->rip_probability=g->experiment_news=0u;
    /* Original closest unused port >=70 parsecs from Daled, but also
     * honor existing saved quest locations and fixed destinations. */
#ifndef ST_QUEST_SCAN_REFERENCE
    best=st_quest_nearest_unused(g,ST_EX_DALED,ST_QUEST_SCAN_EXPERIMENT);
#endif
#if !defined(__SDCC) || defined(ST_QUEST_SCAN_REFERENCE)
    {
        uint8_t w,reference=ST_EVENT_NO_LOCATION;
        uint16_t upper=0u;
        for(w=0u;w<ST_SYSTEMS;w++){
            if(w==g->current || reserved(g,w))continue;
            if(st_quest_distance_improves(st_squared_distance(&g->galaxy.systems[w],
                                         &g->galaxy.systems[ST_EX_DALED]),&upper))reference=w;
        }
#ifdef ST_QUEST_SCAN_REFERENCE
        best=reference;
#else
        assert(best==reference);
#endif
    }
#endif
    g->experiment_offer=best;
}
uint8_t st_experiment_open(const STGame *g) ST_GAME_BANKED {
    return g->experiment_status>=1u && g->experiment_status<ST_EX_FAILED;
}
uint8_t st_experiment_valid(const STGame *g) ST_GAME_BANKED {
    uint8_t w=g->experiment_offer,s=g->experiment_status;
    if(s>ST_EX_ACKNOWLEDGED || g->rip_probability>ST_EX_RIP_INITIAL ||
       (g->experiment_news & ~7u))return 0u;
    if(s && w!=ST_EVENT_NO_LOCATION)return 0u;
    if(w!=ST_EVENT_NO_LOCATION && (w>=ST_SYSTEMS || reserved(g,w) ||
       st_travel_distance(&g->galaxy.systems[w],&g->galaxy.systems[ST_EX_DALED])<70u))return 0u;
    if(s!=ST_EX_FAILED && s!=ST_EX_ACKNOWLEDGED && g->rip_probability)return 0u;
    return 1u;
}
uint8_t st_experiment_event(const STGame *g) ST_GAME_BANKED {
    if(g->game_over || g->encounter.active || g->current>=ST_SYSTEMS)return ST_EVENT_NONE;
    if(g->current==ST_EX_DALED){
        if(st_experiment_open(g))return ST_EVENT_EXPERIMENT_STOP;
        if(g->experiment_status==ST_EX_FAILED)return ST_EVENT_EXPERIMENT_FAILED;
    }
    if(g->current==g->experiment_offer && !g->experiment_status &&
       g->police_score>=-5 && st_campaign_open_quests(g)<=3u)return ST_EVENT_EXPERIMENT_OFFER;
    return ST_EVENT_NONE;
}
uint8_t st_experiment_accept(STGame *g,uint8_t event) ST_GAME_BANKED {
    if(st_experiment_event(g)!=event)return ST_TRADE_UNAVAILABLE;
    st_news_note_local(g,event);
    switch(event){
        case ST_EVENT_EXPERIMENT_OFFER:
            g->experiment_offer=ST_EVENT_NO_LOCATION;g->experiment_status=1u;break;
        case ST_EVENT_EXPERIMENT_STOP:g->experiment_status=ST_EX_READY;break;
        case ST_EVENT_EXPERIMENT_FAILED:g->experiment_status=ST_EX_ACKNOWLEDGED;break;
        default:return ST_TRADE_UNAVAILABLE;
    }
    return ST_TRADE_OK;
}
void st_experiment_advance(STGame *g,uint16_t days) ST_GAME_BANKED {
    if(!days)return;
    if(st_experiment_open(g)){
        if(days>=(uint16_t)(ST_EX_FAILED-g->experiment_status)){
            g->experiment_status=ST_EX_FAILED;
            g->rip_probability=ST_EX_RIP_INITIAL;
            g->experiment_news|=ST_EX_NEWS_FAILURE;
        }else g->experiment_status+=(uint8_t)days;
    }else if(g->experiment_status==ST_EX_FAILED || g->experiment_status==ST_EX_ACKNOWLEDGED){
        /* Palm could underflow the byte on imprisonment; saturate at zero. */
        g->rip_probability=days>=g->rip_probability ? 0u : (uint8_t)(g->rip_probability-days);
    }
}
uint8_t st_experiment_redirect(STGame *g,uint8_t dest) ST_GAME_BANKED {
    uint8_t roll;
    if(!g->rip_probability)return dest;
    roll=(uint8_t)st_random(&g->galaxy,100u);
    if(roll<g->rip_probability || g->rip_probability==ST_EX_RIP_INITIAL){
        g->experiment_news|=ST_EX_NEWS_RIP;
        return (uint8_t)st_random(&g->galaxy,ST_SYSTEMS);
    }
    return dest;
}
