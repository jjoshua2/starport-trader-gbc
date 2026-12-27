/* Starport Trader. SPDX-License-Identifier: GPL-2.0-or-later */
#ifdef __SDCC
#pragma bank 88
#endif
#include <string.h>
#include "loop_rules.h"
#include "map_projection.h"
#include "trade_screen.h"
#ifdef __SDCC
#include "achievement_live.h"
#define complete_sale(g,i,n) st_ach_live_trade(g,i,n,1u)
#define fit_item(g,c,i) st_ach_live_equip(g,c,i)
#else
#define complete_sale st_game_sell
#define fit_item st_game_buy_equipment
#endif

/* Match the order used on commit. In particular each stack consumes
 * part of the credit headroom, even when the whole cargo is profitable. */
void st_bulk_quote(const STGame *g,STBulkQuote *q) ST_GAME_BANKED {
    uint8_t i;
    uint32_t room=ST_MAX_CREDITS-g->credits;
    memset(q,0,sizeof(*q));
    for(i=0u;i<ST_GOODS;i++){
        uint16_t n=g->cargo[i];
        uint32_t paid;
        if(!n)continue;
        if(!g->sell_price[i]){q->kept+=n;continue;}
        paid=(uint32_t)n*g->sell_price[i];
        if(paid>room){paid=room;q->capped=1u;}
        if(paid<g->cost_basis[i])q->losses++;
        q->stacks++;q->units+=n;
        q->proceeds+=paid;q->basis+=g->cost_basis[i];room-=paid;
    }
}
uint8_t st_bulk_commit(STGame *g) ST_GAME_BANKED {
    uint8_t i,changed=0u;
    if(g->game_over || g->encounter.active || g->encounter.arrival_pending || g->frontier.here)return 0u;
    /* Same eligibility as a single port sale. A successful sale cannot
     * invalidate any other local quote. There is one checkpoint at the end. */
    for(i=0u;i<ST_GOODS;i++)if(g->cargo[i] && g->sell_price[i]){
        if(complete_sale(g,i,g->cargo[i])==ST_TRADE_OK)changed=1u;
    }
    return changed;
}

/* A full game copy would exhaust the handheld stack. Snapshot only the
 * fields the two existing shop operations can change. No draw, checkpoint
 * or achievement publication can occur between the two halves. */
uint8_t st_exchange(STGame *g,uint8_t cat,uint8_t slot,uint8_t item,STSwapQuote *q,uint8_t accept) ST_GAME_BANKED {
    int8_t before[ST_SLOTS],*slots;
    uint16_t power[ST_SLOTS];
    uint32_t cash=g->credits;
    uint8_t fuel=g->fuel,status;
    memset(q,0,sizeof(*q));
    if(g->game_over || g->encounter.active || g->encounter.arrival_pending || g->frontier.here ||
       st_game_equipment_buy_status(g,cat,item)!=ST_TRADE_NO_SLOT)return ST_TRADE_UNAVAILABLE;
    status=st_game_equipment_sell_quote(g,cat,slot,&q->refund);
    if(status!=ST_TRADE_OK)return status;
    slots=cat==ST_EQUIP_WEAPON?g->weapon:cat==ST_EQUIP_SHIELD?g->shield:g->gadget;
    q->old=(uint8_t)slots[slot];
    if(q->old==item)return ST_TRADE_UNAVAILABLE;
    memcpy(before,slots,sizeof(before));memcpy(power,g->shield_strength,sizeof(power));
    status=st_game_sell_equipment(g,cat,slot);
    if(status!=ST_TRADE_OK)return status;
    status=st_game_equipment_buy_status(g,cat,item);
    if(status==ST_TRADE_OK){
        status=accept?fit_item(g,cat,item):st_game_buy_equipment(g,cat,item);
        q->cost=cash+q->refund-g->credits;q->cash=g->credits;q->fuel=g->fuel;
        if(accept && status==ST_TRADE_OK)return status;
    }
    memcpy(slots,before,sizeof(before));memcpy(g->shield_strength,power,sizeof(power));
    g->credits=cash;g->fuel=fuel;
    return status;
}

/* Breadth-first search using only the public chart. The first departure
 * uses fuel aboard. Later legs allow refuelling. Remove visited nodes
 * from the search list, and test wormholes only from actual entrances. */
uint8_t st_quest_hop(const STGame *g,uint8_t goal) ST_GAME_BANKED {
    uint8_t first[ST_SYSTEMS],queue[ST_SYSTEMS],next[ST_SYSTEMS+1u];
    uint8_t reachable[ST_MAP_REACHABLE_BYTES];
    uint8_t i,bits,from,to,prev,head=0u,tail=0u,tank,gate;
    const STSystem *worlds=g->galaxy.systems;
    if(goal>=ST_SYSTEMS || goal==g->current)return ST_SYSTEMS;
    if(st_map_is_reachable(g,goal))return goal;
    tank=st_game_fuel_tanks(g);
    /* Reuse the chart's optimized range scan. A two-leg path is optimal
     * here and needs neither the unvisited list nor a second full scan. */
    if(!st_map_reachable_set(g,reachable))return ST_SYSTEMS;
    for(i=0u;i<ST_MAP_REACHABLE_BYTES;i++){
        bits=reachable[i];to=i*8u;
        while(bits){
            if(bits&1u){
                if(st_within_travel_range(&worlds[to],&worlds[goal],tank) ||
                   st_is_wormhole_route(&g->galaxy,to,goal))return to;
                first[to]=to;queue[tail++]=to;
            }
            bits>>=1;to++;
        }
    }
    /* The chart bitset was consumed in index order, so a single walk
     * excludes the entire first frontier from later expansion. */
    prev=ST_SYSTEMS;from=0u;
    for(i=0u;i<ST_SYSTEMS;i++){
        if(i==g->current)continue;
        if(from<tail && queue[from]==i){from++;continue;}
        next[prev]=i;prev=i;
    }
    next[prev]=ST_SYSTEMS;
    while(head<tail){
        from=queue[head++];
        for(gate=0u;gate<ST_WORMHOLES && g->galaxy.wormholes[gate]!=from;gate++){}
        prev=ST_SYSTEMS;
        while((to=next[prev])!=ST_SYSTEMS){
            const STSystem *a=&worlds[from],*b=&worlds[to];
            if(((uint8_t)(a->x+tank-b->x)<=2u*tank &&
                (uint8_t)(a->y+tank-b->y)<=2u*tank &&
                st_within_travel_range(a,b,tank)) ||
               (gate<ST_WORMHOLES && st_is_wormhole_route(&g->galaxy,from,to))){
                first[to]=first[from];
                if(to==goal)return first[to];
                queue[tail++]=to;
                next[prev]=next[to];
            }else prev=to;
        }
    }
    return ST_SYSTEMS;
}
