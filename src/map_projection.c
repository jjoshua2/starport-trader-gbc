#ifdef __SDCC
#pragma bank 3
#endif
#include "map_projection.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "scenario_rules.h"
#include "achievement_live.h"
#endif
#include "bank_rules.h"
#include "campaign.h"
#include "cargo_quests.h"
#include "boss_quests.h"
#include "experiment.h"
#include <string.h>
/* Constant exact pixel projections, including defensive clamping.
 * 512 bytes in bank 3 replace hundreds of software multiply/divide
 * operations during a single Navigator redraw. */
#if ST_MAP_X0 != 1u || ST_MAP_Y0 != 4u || ST_MAP_COLUMNS != 18u || ST_MAP_ROWS != 9u || ST_GALAXY_WIDTH != 150u || ST_GALAXY_HEIGHT != 110u
#error Regenerate map projection tables after changing geometry
#endif
static const uint8_t column_for_x[256]={
    1u,1u,1u,1u,1u,1u,1u,1u,1u,2u,2u,2u,2u,2u,2u,2u,
    2u,3u,3u,3u,3u,3u,3u,3u,3u,4u,4u,4u,4u,4u,4u,4u,
    4u,4u,5u,5u,5u,5u,5u,5u,5u,5u,6u,6u,6u,6u,6u,6u,
    6u,6u,7u,7u,7u,7u,7u,7u,7u,7u,7u,8u,8u,8u,8u,8u,
    8u,8u,8u,9u,9u,9u,9u,9u,9u,9u,9u,10u,10u,10u,10u,10u,
    10u,10u,10u,10u,11u,11u,11u,11u,11u,11u,11u,11u,12u,12u,12u,12u,
    12u,12u,12u,12u,13u,13u,13u,13u,13u,13u,13u,13u,13u,14u,14u,14u,
    14u,14u,14u,14u,14u,15u,15u,15u,15u,15u,15u,15u,15u,16u,16u,16u,
    16u,16u,16u,16u,16u,16u,17u,17u,17u,17u,17u,17u,17u,17u,18u,18u,
    18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,
    18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,
    18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,
    18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,
    18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,
    18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,
    18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,18u,
};
static const uint8_t row_for_y[256]={
    4u,4u,4u,4u,4u,4u,4u,4u,4u,4u,4u,4u,4u,5u,5u,5u,
    5u,5u,5u,5u,5u,5u,5u,5u,5u,6u,6u,6u,6u,6u,6u,6u,
    6u,6u,6u,6u,6u,7u,7u,7u,7u,7u,7u,7u,7u,7u,7u,7u,
    7u,8u,8u,8u,8u,8u,8u,8u,8u,8u,8u,8u,8u,8u,9u,9u,
    9u,9u,9u,9u,9u,9u,9u,9u,9u,9u,10u,10u,10u,10u,10u,10u,
    10u,10u,10u,10u,10u,10u,11u,11u,11u,11u,11u,11u,11u,11u,11u,11u,
    11u,11u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
    12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
    12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
    12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
    12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
    12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
    12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
    12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
    12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
    12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,12u,
};
uint8_t st_map_column(const STSystem *system){return column_for_x[system->x];}
uint8_t st_map_row(const STSystem *system){return row_for_y[system->y];}
#if !defined(__SDCC) || !defined(ST_MAP_NAV_REFERENCE)
/* Direct linear chart offset, avoiding two calls and a multiplication for
 * each of the 120 worlds. Same exact clamping as the original projection. */
static const uint8_t cell_row_offset[256]={
    0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,0u,18u,18u,18u,
    18u,18u,18u,18u,18u,18u,18u,18u,18u,36u,36u,36u,36u,36u,36u,36u,
    36u,36u,36u,36u,36u,54u,54u,54u,54u,54u,54u,54u,54u,54u,54u,54u,
    54u,72u,72u,72u,72u,72u,72u,72u,72u,72u,72u,72u,72u,72u,90u,90u,
    90u,90u,90u,90u,90u,90u,90u,90u,90u,90u,108u,108u,108u,108u,108u,108u,
    108u,108u,108u,108u,108u,108u,126u,126u,126u,126u,126u,126u,126u,126u,126u,126u,
    126u,126u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,
    144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,
    144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,
    144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,
    144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,
    144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,
    144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,
    144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,
    144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,
    144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,144u,
};
uint8_t st_map_cell(const STSystem *system){
    return (uint8_t)(cell_row_offset[system->y]+column_for_x[system->x]-ST_MAP_X0);
}
#endif
static inline uint8_t direct_range(const STSystem *a,const STSystem *b,uint8_t fuel){
    uint8_t dx=a->x>=b->x?a->x-b->x:b->x-a->x;
    uint8_t dy=a->y>=b->y?a->y-b->y:b->y-a->y;
    /* A direct route cannot fit if either axis alone exceeds the tank. */
    return dx<=fuel && dy<=fuel && st_within_travel_range(a,b,fuel);
}
uint8_t st_map_is_reachable(const STGame *g,uint8_t next) ST_MAP_BANKED {
    if(next>=ST_SYSTEMS || next==g->current)return 0u;
    if(direct_range(&g->galaxy.systems[g->current],&g->galaxy.systems[next],g->fuel))return 1u;
    return st_is_wormhole_route(&g->galaxy,g->current,next);
}

#if !defined(__SDCC) || !defined(ST_MAP_NAV_REFERENCE)
/* One banked entry per cursor move, rather than one per rejected world.
 * Advance the existing index and pointer together, wrapping explicitly.
 * Resolve the directed wormhole once; no persistent cache or mutation. */
uint8_t st_map_next_target(const STGame *g,uint8_t previous,uint8_t forward) ST_MAP_BANKED {
    uint8_t idx=previous,n,exit=ST_SYSTEMS;
#ifdef ST_ACHIEVEMENT_REVIEW
    uint8_t reverse=ST_SYSTEMS;
#endif
    const STSystem *world,*home;
    if(g->current>=ST_SYSTEMS || previous>=ST_SYSTEMS)return previous;
    home=&g->galaxy.systems[g->current];
    world=&g->galaxy.systems[idx];
    for(n=0u;n<ST_WORMHOLES;n++){
        if(g->galaxy.wormholes[n]==g->current){
            exit=g->galaxy.wormholes[n+1u==ST_WORMHOLES?0u:n+1u];
#ifdef ST_ACHIEVEMENT_REVIEW
            if(g->galaxy.scenario==ST_RULE_NETWORK)reverse=g->galaxy.wormholes[n?n-1u:ST_WORMHOLES-1u];
#endif
            break;
        }
    }
    for(n=0u;n<ST_SYSTEMS;n++){
        if(forward){
            if(++idx==ST_SYSTEMS){idx=0u;world=g->galaxy.systems;}
            else ++world;
        }else{
            if(!idx){idx=ST_SYSTEMS-1u;world=&g->galaxy.systems[idx];}
            else {--idx;--world;}
        }
        if(idx!=g->current && (idx==exit ||
#ifdef ST_ACHIEVEMENT_REVIEW
            idx==reverse ||
#endif
            direct_range(home,world,g->fuel)))return idx;
    }
    return previous;
}
#endif

/* A full chart needs every reachable destination. Resolve the single
 * directed wormhole exit once instead of scanning six entries 120 times.
 * The bitset is caller scratch, never persisted or retained across ports. */
uint8_t st_map_reachable_set(const STGame *g,uint8_t bits[ST_MAP_REACHABLE_BYTES]) ST_MAP_BANKED {
    const STSystem *home,*system;
    uint8_t i,count=0u,exit=ST_SYSTEMS,mask=1u;
#ifdef ST_ACHIEVEMENT_REVIEW
    uint8_t reverse=ST_SYSTEMS;
#endif
    uint8_t *byte=bits;
#ifndef ST_MAP_BOUNDS_REFERENCE
    uint8_t fuel,xlo,xhi,ylo,yhi;
    uint16_t limit,sq_limit;
#endif
    memset(bits,0,ST_MAP_REACHABLE_BYTES);
    if(g->current>=ST_SYSTEMS)return 0u;
    home=&g->galaxy.systems[g->current];
#ifndef ST_MAP_BOUNDS_REFERENCE
    /* Precompute the axis-aligned fuel box and exact squared threshold
     * once, instead of recalculating them for every world. Saturate at
     * byte boundaries even for synthetic or defensive input coordinates. */
    fuel=g->fuel;
    xlo=home->x>=fuel?(uint8_t)(home->x-fuel):0u;
    ylo=home->y>=fuel?(uint8_t)(home->y-fuel):0u;
    limit=(uint16_t)home->x+fuel;xhi=limit>255u?255u:(uint8_t)limit;
    limit=(uint16_t)home->y+fuel;yhi=limit>255u?255u:(uint8_t)limit;
    sq_limit=(uint16_t)fuel*(fuel+1u);
#endif
    for(i=0u;i<ST_WORMHOLES;++i){
        if(g->galaxy.wormholes[i]==g->current){
            exit=g->galaxy.wormholes[i+1u==ST_WORMHOLES?0u:i+1u];
#ifdef ST_ACHIEVEMENT_REVIEW
            if(g->galaxy.scenario==ST_RULE_NETWORK)reverse=g->galaxy.wormholes[i?i-1u:ST_WORMHOLES-1u];
#endif
            break;
        }
    }
    system=g->galaxy.systems;
    for(i=0u;i<ST_SYSTEMS;++i,++system){
        if(i!=g->current && (i==exit ||
#ifdef ST_ACHIEVEMENT_REVIEW
            i==reverse ||
#endif
#ifdef ST_MAP_BOUNDS_REFERENCE
            direct_range(home,system,g->fuel)
#else
            fuel==255u || (system->x>=xlo && system->x<=xhi &&
            system->y>=ylo && system->y<=yhi && st_squared_distance(home,system)<=sq_limit)
#endif
            )){
            *byte|=mask;
            ++count;
        }
        mask<<=1;
        if(!mask){mask=1u;++byte;}
    }
    return count;
}

void st_map_voyage_preview(const STGame *g,uint8_t target,uint8_t jump,STVoyagePreview *q) ST_MAP_BANKED {
    STBank bank={0};
    uint32_t mandatory;
    memset(q,0,sizeof(*q));
    if(g->game_over || target>=ST_SYSTEMS || target==g->current){
        q->status=ST_TRAVEL_INVALID;return;
    }
    mandatory=st_game_next_service_cost(g);
    if(st_is_wormhole_route(&g->galaxy,g->current,target))
        mandatory+=(uint32_t)st_game_fuel_cost(g)*25u;
    q->required_cash=mandatory;
    if(g->debt>ST_BANK_MAX_DEBT_FOR_TRAVEL){q->status=ST_TRAVEL_DEBT_LIMIT;return;}
    if(g->credits<mandatory){q->status=ST_TRAVEL_NO_FUNDS;return;}
    /* Singularity still uses the ordinary cash/debt preflight, but no
     * fees, interest, fuel or time are actually consumed. */
    if(jump)return;
    bank.credits=g->credits-mandatory;bank.debt=g->debt;
    q->interest=st_bank_interest(&bank);
    q->cash_paid=g->credits-bank.credits;
    q->debt_added=bank.debt-g->debt;
}

/* Only worlds already named by st_draw_campaign_log. Never disclose
 * procedurally placed offers, the artifact buyer or future boss clues. */
/* Stored IDs never depend on the order of visible quest cards or on the
 * current step of a multi-port mission. Do not renumber these values. */
enum { PIN_MOON=1, PIN_MEDICINE=2, PIN_JAREK=3, PIN_INVASION=4, PIN_WILD=5,
       PIN_REACTOR=6, PIN_MONSTER=7, PIN_DRAGONFLY=8, PIN_EXPERIMENT=9, PIN_SURVEY=10 };
static uint8_t objective(const STGame *g,uint8_t id){
    switch(id){
    case PIN_MOON:if(g->campaign.moon_bought)return ST_EVENT_UTOPIA;break;
    case PIN_MEDICINE:if(g->campaign.medicine==1u)return ST_EVENT_JAPORI;break;
    case PIN_JAREK:if(g->campaign_extra.jarek==1u)return ST_EVENT_DEVIDIA;break;
    case PIN_INVASION:
        if((g->campaign_extra.invasion && g->campaign_extra.invasion<ST_INVASION_FAILED) ||
           g->campaign_extra.invasion==ST_INVASION_REWARD)return ST_EVENT_GEMULON;
        break;
    case PIN_WILD:if(g->wild.status==1u)return ST_EVENT_KRAVAT;break;
    case PIN_REACTOR:
        if((g->cargo_quests.reactor && st_reactor_active(g)) ||
           g->cargo_quests.reactor==ST_REACTOR_REWARD)return ST_REACTOR_NIX;
        break;
    case PIN_MONSTER:if(g->monster_status==1u || g->monster_status==2u)return ST_BOSS_ACAMAR;break;
    case PIN_DRAGONFLY:
        if(g->dragonfly_status>=1u && g->dragonfly_status<=6u)
            return st_boss_dragonfly_target(g->dragonfly_status);
        break;
    case PIN_EXPERIMENT:if(g->experiment_status && st_experiment_open(g))return ST_EX_DALED;break;
#ifdef ST_ACHIEVEMENT_REVIEW
    case PIN_SURVEY:return st_ach_live_legacy_target(g,0);
#endif
    }
    return ST_SYSTEMS;
}
uint8_t st_map_pinned_world(const STGame *g) ST_MAP_BANKED {
    return objective(g,g->career_extension[ST_QUEST_PIN_BYTE]);
}
void st_map_pin(STGame *g,uint8_t world,uint8_t prefer_legacy) ST_MAP_BANKED {
    uint8_t id;
    g->career_extension[ST_QUEST_PIN_BYTE]=0u;
    if(world>=ST_SYSTEMS)return;
#ifdef ST_ACHIEVEMENT_REVIEW
    if(prefer_legacy && objective(g,PIN_SURVEY)==world){
        g->career_extension[ST_QUEST_PIN_BYTE]=PIN_SURVEY;return;
    }
#else
    (void)prefer_legacy;
#endif
    for(id=1u;id<=ST_MAP_QUEST_MAX;id++)if(objective(g,id)==world){
        g->career_extension[ST_QUEST_PIN_BYTE]=id;return;
    }
}
uint8_t st_map_quest_targets(const STGame *g,uint8_t worlds[ST_MAP_QUEST_MAX]) ST_MAP_BANKED {
    uint8_t id,n=0u;
    for(id=1u;id<=ST_MAP_QUEST_MAX;id++){
        uint8_t world=objective(g,id);
        if(world>=ST_SYSTEMS)continue;
#ifdef ST_ACHIEVEMENT_REVIEW
        if(id==PIN_SURVEY){
            uint8_t i;
            for(i=0u;i<n;i++)if(worlds[i]==world)return n;
        }
#endif
        worlds[n++]=world;
    }
    return n;
}
uint8_t st_map_next_quest(const STGame *g,uint8_t previous,uint8_t forward) ST_MAP_BANKED {
    uint8_t worlds[ST_MAP_QUEST_MAX],n,i,world,best=previous,best_distance=ST_SYSTEMS+1u;
    if(previous>=ST_SYSTEMS)previous=g->current;
    n=st_map_quest_targets(g,worlds);
    for(i=0u;i<n;i++){
        uint8_t distance;
        world=worlds[i];
        if(!st_map_is_reachable(g,world))continue;
        if(forward)distance=world>previous?world-previous:ST_SYSTEMS-previous+world;
        else distance=world<previous?previous-world:ST_SYSTEMS-world+previous;
        if(distance<best_distance){best=world;best_distance=distance;}
    }
    return best;
}
