#ifdef __SDCC
#pragma bank 3
#endif
#include "map_projection.h"
#include "bank_rules.h"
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

/* A full chart needs every reachable destination. Resolve the single
 * directed wormhole exit once instead of scanning six entries 120 times.
 * The bitset is caller scratch, never persisted or retained across ports. */
uint8_t st_map_reachable_set(const STGame *g,uint8_t bits[ST_MAP_REACHABLE_BYTES]) ST_MAP_BANKED {
    const STSystem *home,*system;
    uint8_t i,count=0u,exit=ST_SYSTEMS,mask=1u;
    uint8_t *byte=bits;
    memset(bits,0,ST_MAP_REACHABLE_BYTES);
    if(g->current>=ST_SYSTEMS)return 0u;
    home=&g->galaxy.systems[g->current];
    for(i=0u;i<ST_WORMHOLES;++i){
        if(g->galaxy.wormholes[i]==g->current){
            exit=g->galaxy.wormholes[i+1u==ST_WORMHOLES?0u:i+1u];
            break;
        }
    }
    system=g->galaxy.systems;
    for(i=0u;i<ST_SYSTEMS;++i,++system){
        if(i!=g->current && (i==exit || direct_range(home,system,g->fuel))){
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
