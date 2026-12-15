/* Rule-level checks. The cartridge test also flies to the gate via normal warp.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "frontier.h"
#include "lifetime.h"
#include "scenario_rules.h"

uint8_t st_ach_live_legacy_target(const STGame *game,uint8_t *report){
    (void)game;(void)report;return ST_SYSTEMS;
}
static STGame g;
static STFrontierRecord history;
#define f g.frontier

static void check(void){assert(st_front_valid(&g,1u));}
static void act(uint8_t a){assert(st_front_act(&g,a)==F_OK);check();}
static void fly(uint8_t p){assert(st_front_fly(&g,p)==F_OK);check();}
static void start(uint8_t c,uint8_t publish){
    assert(st_game_new(&g,98751u,0u));
    f.record=history;
    assert(st_front_begin(&g,c,0u)==F_LOCKED);
    assert(st_front_begin(&g,c,1u)==F_OK);
    assert(!f.standing[0] && !f.standing[1] && !f.standing[2]);
    assert(!st_game_has_gadget(&g,F_SURVEY));
    assert(st_front_route(&g,F_HAVEN));
    act(F_INVESTIGATE);
    g.current=f.gate;
    st_front_clock(&g);
    act(publish?F_PUBLISH:F_RESERVE);
    fly(F_HAVEN);
    assert(!st_front_route(&g,F_CORE));
    assert(st_front_route(&g,F_VALE));
    act(F_COMMIT);
    assert(st_front_route(&g,F_CORE)==F_CLOSED);
    assert(st_game_travel(&g,f.origin)==ST_TRAVEL_INVALID);
    assert(st_game_buy(&g,0u,1u)==ST_TRADE_NONE);
    assert(f.turns==8u);
}
static void finish(uint8_t policy){
    STFrontierRecord before;
    fly(F_DAWN);
    act(policy);
    before=f.record;
    assert(st_front_act(&g,policy)!=F_OK);
    assert(!memcmp(&before,&f.record,sizeof(before)));
    assert(f.stage==F_WON);
    f.proof=0u;assert(!st_front_valid(&g,1u));f.proof=1u;
    history=f.record;
}
static void path(uint8_t publish){
    uint32_t credits;
    start(F_PATH,publish);
    g.credits=ST_MAX_CREDITS;
    fly(F_CAIRN);
    assert(!st_front_quote(&g,6u,0u));
    assert(st_front_act(&g,F_SITE)==F_NEED && !f.proof);
    assert(st_front_act(&g,F_DECIDE)!=F_OK);
    assert(st_front_route(&g,F_SPIRE));
    fly(F_VALE);act(F_SITE);
    fly(F_CAIRN);act(F_SITE);act(F_ALT);
    assert(st_front_quote(&g,6u,0u));
    credits=g.credits;
    assert(st_front_act(&g,F_ALT)!=F_OK && g.credits==credits);
    fly(F_SPIRE);
    if(!publish){
        assert(st_front_act(&g,F_TREATY)==F_NEED);
        fly(F_CAIRN);fly(F_VALE);act(F_TREATY);fly(F_CAIRN);fly(F_SPIRE);
    }
    act(publish?F_ALT:F_TREATY);
    finish(publish?F_DECIDE:F_GRANT);
    assert(!st_front_allowed(&history,F_SHIELD));
}
static void quantities(void){
    uint8_t n;
    uint16_t q;
    uint32_t cash;
    start(F_LIFE,1u);
    fly(F_VALE);
    q=st_front_quote(&g,ST_GOOD_FOOD,0u);
    g.credits=cash=5UL*q;
    assert(!st_front_limit(&g,ST_GOOD_FOOD,0u,&n) && n==5u);
    g.leave_empty=st_game_cargo_bays(&g)-4u;
    assert(!st_front_limit(&g,ST_GOOD_FOOD,0u,&n) && n==4u);
    assert(st_front_order(&g,ST_GOOD_FOOD,0u,5u)!=F_OK);
    assert(!g.cargo[ST_GOOD_FOOD] && g.credits==cash);
    assert(!st_front_order(&g,ST_GOOD_FOOD,0u,4u));
    assert(g.credits==q && g.cargo[ST_GOOD_FOOD]==4u);
    assert(st_front_trade(&g,ST_GOOD_FOOD,0u)==F_SPACE);
    act(F_SITE);
    assert(!st_front_limit(&g,ST_GOOD_FOOD,1u,&n) && n==1u);
    assert(st_front_order(&g,ST_GOOD_FOOD,1u,2u)!=F_OK);
    assert(g.credits==q && g.cargo[ST_GOOD_FOOD]==4u);
    assert(!st_front_trade(&g,ST_GOOD_FOOD,1u));
    assert(st_front_trade(&g,ST_GOOD_FOOD,1u)==F_LOCKED);
    act(F_ABORT);
    assert(!st_front_order(&g,ST_GOOD_FOOD,1u,3u));
    assert(!g.cargo[ST_GOOD_FOOD] && !g.cost_basis[ST_GOOD_FOOD]);
    assert(st_front_job(&g,F_SUPPLY)==F_ROUTE);
    fly(F_HAVEN);
    assert(!st_front_job(&g,F_SUPPLY));
    cash=g.credits;
    assert(!st_front_job(&g,0u) && f.receipt==3u && g.credits==cash);
}
static void relief(void){
    uint8_t i,bays;
    uint16_t price;
    uint32_t credits;
    start(F_LIFE,1u);
    assert(st_front_job(&g,F_SURVEY_JOB)==F_OK);
    for(i=0;i<6;i++)fly(i%2?F_HAVEN:F_VALE);
    assert(!f.job && f.receipt==3u);
    fly(F_VALE);
    assert(st_front_route(&g,F_EMBER)==F_CLOSED);
    fly(F_CAIRN);
    assert(f.loss==F_TIME && !f.relay && f.ember==F_LOST);
    act(F_SITE);fly(F_HAVEN);fly(F_CORE);
    assert(!(f.record.clears&F_BIT(F_LIFE)));
    start(F_LIFE,1u);
    fly(F_VALE);
    price=st_front_quote(&g,ST_GOOD_FOOD,0u);credits=g.credits;
    for(i=0;i<3u;i++)assert(st_front_trade(&g,ST_GOOD_FOOD,0u)==F_OK);
    assert(credits-g.credits==3u*price);
    act(F_SITE);
    /* Arrive on jump seven. An invalid choice must leave the ferry
     * available, and a rescue on the eighth must still allow a clear. */
    fly(F_HAVEN);fly(F_VALE);fly(F_CAIRN);fly(F_HAVEN);fly(F_VALE);
    fly(F_EMBER);
    assert(f.turns==1u && !f.ember);
    bays=st_game_cargo_bays(&g);
    assert(st_front_act(&g,F_ALT)==F_LOCKED);
    assert(f.turns==1u && !f.ember);
    act(F_SITE);
    assert(f.stage==F_CUT && !f.loss && f.ember==F_RESCUE && !f.turns);
    assert(f.here==F_CAIRN && st_game_cargo_bays(&g)==bays-4);
    assert(st_front_act(&g,F_SITE)==F_NEED);
    fly(F_HAVEN);assert(st_game_cargo_bays(&g)==bays);
    fly(F_CAIRN);act(F_SITE);act(F_SITE);
    assert(!g.cargo[ST_GOOD_FOOD] && !g.cost_basis[ST_GOOD_FOOD]);
    fly(F_SPIRE);act(F_TREATY);finish(F_GRANT);
}
static void shipment(void){
    start(F_SILENT,0u);
    assert(g.galaxy.scenario==ST_RULE_POLICE);
    fly(F_VALE);act(F_SITE);
    assert(st_front_trade(&g,ST_GOOD_CRYSTALS,1u)==F_LOCKED);
    assert(st_front_seizure(&g,F_CAIRN) && !st_front_seizure(&g,F_EMBER));
    assert(st_front_fly(&g,F_CAIRN)==F_SEIZED);
    assert(!g.cargo[ST_GOOD_CRYSTALS] && f.stage==F_FAILED);
    act(F_SITE);fly(F_HAVEN);fly(F_CORE);
    start(F_SILENT,0u);
    fly(F_VALE);act(F_SITE);fly(F_EMBER);act(F_ALT);
    assert(f.here==F_CAIRN && f.ember==F_SALVAGE);
    act(F_SITE);act(F_SITE);fly(F_SPIRE);act(F_TREATY);finish(F_DECIDE);
}
static void duel(void){
    uint8_t attempt;
    for(attempt=0;attempt<3u;attempt++){
        start(F_SHIELD,0u);g.kills=99u;
        fly(F_VALE);act(F_SITE);fly(F_CAIRN);act(F_SITE);act(F_SITE);fly(F_SPIRE);
        assert(st_front_route(&g,F_DAWN));
        if(attempt==0u)g.hull=1u;
        act(F_FIGHT);
        if(attempt==0u){assert(f.loss==F_DAMAGE && g.hull);continue;}
        if(attempt==1u){act(F_RETREAT);assert(f.loss==F_WITHDRAW);continue;}
        while(f.foe)act(F_FIGHT);
        assert(f.relation==F_DEAD && g.kills==100u);
        assert(st_front_act(&g,F_FIGHT)==F_ROUTE);
        finish(F_DECIDE);
    }
}
static void trade_and_relief(void){
    uint16_t buy,sell;
    uint32_t total;
    start(F_PATH,1u);
    buy=st_front_quote(&g,0u,0u);
    for(uint8_t i=0u;i<4u;i++)assert(st_front_trade(&g,0u,0u)==F_OK);
    assert(!st_lifetime_read(&g,ST_MARGIN));
    assert(!st_front_job(&g,F_SUPPLY));
    fly(F_CAIRN);
    assert(!st_front_quote(&g,6u,0u));
    assert(!st_front_job(&g,F_SUPPLY));
    assert(st_front_quote(&g,6u,0u) && st_front_embargo(&f,F_VALE));
    assert(!st_lifetime_read(&g,ST_MARGIN) && g.cost_basis[0]==2u*buy);
    sell=st_front_quote(&g,0u,1u);
    assert(sell>buy && st_front_trade(&g,0u,1u)==F_OK);
    total=(uint32_t)sell-buy;
    assert(st_lifetime_read(&g,ST_MARGIN)==total && g.cost_basis[0]==buy);
    g.credits=ST_MAX_CREDITS-3u;
    assert(st_front_trade(&g,0u,1u)==F_OK);
    total+=3u;total-=buy;
    assert(g.credits==ST_MAX_CREDITS && !g.cost_basis[0]);
    assert(st_lifetime_read(&g,ST_MARGIN)==total);
    assert(st_front_trade(&g,0u,1u)==F_NEED && st_lifetime_read(&g,ST_MARGIN)==total);
}
static void yard(void){
    uint8_t bays;
    start(F_PATH,0u);g.credits=100000u;g.debt=0;
    bays=st_game_cargo_bays(&g);
    assert(st_front_fit(&g,F_CRADLE,1u)==F_OK);
    assert(st_game_cargo_bays(&g)==bays-2);
    assert(st_front_fit(&g,F_CRADLE,1u)==F_SLOT);
    fly(F_VALE);fly(F_EMBER);act(F_SPECIAL);
    assert(f.passengers==1u);
    fly(F_HAVEN);act(F_ABORT);fly(F_CAIRN);act(F_SITE);fly(F_HAVEN);fly(F_CORE);
    g.galaxy.systems[g.current].market.tech=7u;
    assert(st_game_ship_transfer_count(&g,2u,ST_EQUIP_GADGET)==1u);
    assert(st_game_purchase_ship(&g,2u)==ST_TRADE_OK);
    assert(st_game_cargo_bays(&g)==18u);
    assert(st_game_sell_equipment(&g,ST_EQUIP_GADGET,0u)==ST_TRADE_OK);
    assert(st_game_cargo_bays(&g)==20u);
    fly(F_HAVEN);
    assert(st_front_fit(&g,F_RIG,1u)==F_OK);
    check();
}
int main(void){
    assert(!st_front_allowed(&history,F_SILENT));
    path(1u);path(0u);
    assert(history.clears==1u && history.stories==3u);
    quantities();relief();assert(st_front_allowed(&history,F_SHIELD));
    shipment();duel();assert(history.clears==15u);
    trade_and_relief();yard();
    puts("Frontier routes, distinct clears, loss, seizure, duel and yard passed");
    return 0;
}
