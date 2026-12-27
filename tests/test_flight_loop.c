/* Integrated flight shortcuts compared with ordinary port operations.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "loop_rules.h"
#include "map_projection.h"

/* No lifetime survey is active in these ordinary generated careers. */
uint8_t st_ach_live_legacy_target(const STGame *game,uint8_t *report){
    (void)game;(void)report;return ST_SYSTEMS;
}
static void sales(void){
    STGame g,before,ordinary;
    STBulkQuote q;
    assert(st_game_new(&g,1u,1u));
    g.cargo[0]=6u;g.sell_price[0]=38u;g.cost_basis[0]=174u;
    g.cargo[1]=2u;g.sell_price[1]=0u;g.cost_basis[1]=118u;
    g.cargo[2]=5u;g.sell_price[2]=110u;g.cost_basis[2]=580u;
    ordinary=before=g;
    st_bulk_quote(&g,&q);
    assert(!memcmp(&g,&before,sizeof(g)));
    assert(q.proceeds==778u && q.basis==754u && q.losses==1u && q.stacks==2u);
    assert(q.kept==2u && q.units==11u && !q.capped);
    assert(st_game_sell(&ordinary,0u,6u)==ST_TRADE_OK);
    assert(st_game_sell(&ordinary,2u,5u)==ST_TRADE_OK);
    assert(st_bulk_commit(&g) && !memcmp(&g,&ordinary,sizeof(g)));
    assert(!st_bulk_commit(&g) && !memcmp(&g,&ordinary,sizeof(g)));
    g=before;g.credits=ST_MAX_CREDITS-100u;
    st_bulk_quote(&g,&q);
    assert(q.proceeds==100u && q.capped && q.losses==2u);
    assert(st_bulk_commit(&g) && g.credits==ST_MAX_CREDITS && g.cargo[1]==2u);
    g=before;g.encounter.active=1u;ordinary=g;
    assert(!st_bulk_commit(&g) && !memcmp(&g,&ordinary,sizeof(g)));
}
static void exchange(void){
    STGame g,before,ordinary;
    STSwapQuote q;
    assert(st_game_new(&g,1u,1u));
    g.galaxy.systems[g.current].market.tech=7u;
    g.credits=0u;before=g;
    assert(st_exchange(&g,ST_EQUIP_WEAPON,0u,1u,&q,1u)==ST_TRADE_NO_FUNDS);
    assert(!memcmp(&g,&before,sizeof(g)));
    g.debt=100u;g.credits=18000u;before=g;
    assert(st_exchange(&g,ST_EQUIP_WEAPON,0u,1u,&q,1u)==ST_TRADE_DEBT);
    assert(!memcmp(&g,&before,sizeof(g)));
    g.debt=0u;ordinary=before=g;
    assert(st_exchange(&g,ST_EQUIP_WEAPON,0u,0u,&q,1u)==ST_TRADE_UNAVAILABLE);
    assert(st_exchange(&g,ST_EQUIP_WEAPON,0u,1u,&q,0u)==ST_TRADE_OK);
    assert(!memcmp(&g,&before,sizeof(g)));
    assert(st_game_sell_equipment(&ordinary,ST_EQUIP_WEAPON,0u)==ST_TRADE_OK);
    assert(ordinary.credits==before.credits+q.refund);
    assert(st_game_buy_equipment(&ordinary,ST_EQUIP_WEAPON,1u)==ST_TRADE_OK);
    assert(q.cash==ordinary.credits && q.cash+q.cost==before.credits+q.refund);
    assert(st_exchange(&g,ST_EQUIP_WEAPON,0u,1u,&q,1u)==ST_TRADE_OK);
    assert(!memcmp(&g,&ordinary,sizeof(g)));
}
static void refit(void){
    STGame g,before;
    STSwapQuote q;
    assert(st_game_new(&g,3u,1u));
    g.ship_type=ST_SHIP_GRASSHOPPER;
    g.galaxy.systems[g.current].market.tech=7u;
    g.credits=50000UL;
    g.shield[0]=g.shield[1]=0;
    g.shield_strength[0]=4u;g.shield_strength[1]=7u;
    before=g;
    assert(st_exchange(&g,ST_EQUIP_SHIELD,0u,1u,&q,0u)==ST_TRADE_OK);
    assert(!memcmp(&g,&before,sizeof(g)));
    assert(st_exchange(&g,ST_EQUIP_SHIELD,0u,1u,&q,1u)==ST_TRADE_OK);
    assert(g.shield_strength[0]==7u && g.shield_strength[1]==st_shields[1].power);

    g.gadget[0]=ST_GADGET_EXTRA_BAYS;g.gadget[1]=ST_GADGET_NAVIGATING;
    g.gadget[2]=ST_GADGET_FUEL_COMPACTOR;
    g.fuel=st_game_fuel_tanks(&g);
    g.cargo[0]=st_game_cargo_bays(&g);
    before=g;
    assert(st_exchange(&g,ST_EQUIP_GADGET,0u,ST_GADGET_TARGETING,&q,1u)==ST_TRADE_NO_SPACE);
    assert(!memcmp(&g,&before,sizeof(g)));
    assert(st_exchange(&g,ST_EQUIP_GADGET,2u,ST_GADGET_TARGETING,&q,0u)==ST_TRADE_OK);
    assert(q.fuel<g.fuel && !memcmp(&g,&before,sizeof(g)));
    assert(st_exchange(&g,ST_EQUIP_GADGET,2u,ST_GADGET_TARGETING,&q,1u)==ST_TRADE_OK);
    assert(g.fuel==q.fuel && g.fuel==st_game_fuel_tanks(&g));
}
/* Independent shortest distances to a public target, using ordinary map
 * eligibility in reverse, including one-way wormholes. */
static void routes(void){
    STGame g,before;
    uint8_t d[ST_SYSTEMS],changed,i,j,k,best,hop,goal=41u;
    unsigned indirect=0u;
    assert(st_game_new(&g,27u,1u));
    memset(d,ST_SYSTEMS,sizeof(d));d[goal]=0u;
    g.fuel=st_game_fuel_tanks(&g);
    do{
        changed=0u;
        for(i=0u;i<ST_SYSTEMS;i++){
            g.current=i;
            for(j=0u;j<ST_SYSTEMS;j++)if(d[j]+1u<d[i] && st_map_is_reachable(&g,j)){
                d[i]=d[j]+1u;changed=1u;
            }
        }
    }while(changed);
    for(k=0u;k<3u;k++){
        g.fuel=k==0u?0u:k==1u?6u:st_game_fuel_tanks(&g);
        for(i=0u;i<ST_SYSTEMS;i++){
            g.current=i;before=g;best=ST_SYSTEMS;
            if(i!=goal)for(j=0u;j<ST_SYSTEMS;j++)
                if(d[j]<best && st_map_is_reachable(&g,j))best=d[j];
            hop=st_quest_hop(&g,goal);
            assert(!memcmp(&g,&before,sizeof(g)));
            if(best==ST_SYSTEMS)assert(hop==ST_SYSTEMS);
            else{
                assert(st_map_is_reachable(&g,hop) && d[hop]==best);
                if(best)indirect++;
            }
        }
    }
    assert(indirect && st_quest_hop(&g,ST_SYSTEMS)==ST_SYSTEMS);
}
int main(void){
    sales();exchange();refit();routes();
    puts("PASS flight loop sales, trade-in rollback and public routes");
    return 0;
}
