/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "crew.h"
#include "save_codec.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static STGame game,restored;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];

static uint8_t reachable_world(const STGame *g){
    uint8_t destination;
    for(destination=0u;destination<ST_SYSTEMS;destination++){
        if(destination!=g->current &&
           !st_is_wormhole_route(&g->galaxy,g->current,destination) &&
           st_travel_distance(&g->galaxy.systems[g->current],&g->galaxy.systems[destination])<=g->fuel)
            return destination;
    }
    return ST_SYSTEMS;
}

int main(void){
    uint8_t destination,good,cheaper=0u;
    uint16_t initial_buys[ST_GOODS],wages;

    assert(st_game_new(&game,123123UL,2u));
    assert(st_crew_valid(&game) && !st_crew_capacity(game.ship_type));
    restored=game;
    assert(st_crew_hire(&game,ST_SKILL_PILOT)==ST_TRADE_UNAVAILABLE);
    assert(st_crew_hire(&game,ST_CREW_ROLES)==ST_TRADE_UNAVAILABLE);
    assert(!memcmp(&game,&restored,sizeof(game)));

    game.galaxy.systems[game.current].market.tech=7u;
    game.credits=200000UL;
    assert(st_game_purchase_ship(&game,7u)==ST_TRADE_OK);
    assert(st_crew_capacity(game.ship_type)==2u);

    memcpy(initial_buys,game.buy_price,sizeof(initial_buys));
    restored=game;
    assert(st_crew_hire(&game,ST_SKILL_TRADER)==ST_TRADE_UNAVAILABLE);
    assert(!memcmp(&game,&restored,sizeof(game)));

    /* This saved roster represents a trader signed in the expanded preview. */
    game.services.crew_roles=1u<<ST_SKILL_TRADER;
    game.services.fees_paid=st_crew_role_wage(ST_SKILL_TRADER);
    st_crew_refresh(&game);
    st_save_store_slots(ram,&game);
    assert(st_save_load_slots(&game,ram));
    assert(st_game_effective_skill(&game,ST_SKILL_TRADER)==7u && game.trader_skill==7u);
    assert(st_game_effective_skill(&game,ST_SKILL_PILOT)==5u);
    assert(!memcmp(game.sell_price,restored.sell_price,sizeof(game.sell_price)));
    assert(!memcmp(&game.galaxy,&restored.galaxy,sizeof(game.galaxy)));
    for(good=0u;good<ST_GOODS;good++){
        assert(game.buy_price[good]<=initial_buys[good]);
        if(game.buy_price[good])assert(game.buy_price[good]>game.sell_price[good]);
        if(game.buy_price[good]<initial_buys[good])cheaper=1u;
    }
    assert(cheaper);
    assert(st_crew_dismiss(&game,ST_SKILL_TRADER)==ST_TRADE_OK);
    assert(game.credits==restored.credits);
    assert(game.services.fees_paid==st_crew_role_wage(ST_SKILL_TRADER));
    assert(game.trader_skill==5u);
    assert(!memcmp(initial_buys,game.buy_price,sizeof(initial_buys)));
    assert(st_crew_hire(&game,ST_SKILL_TRADER)==ST_TRADE_UNAVAILABLE);

    game.credits=1000u;
    game.services.crew_roles=(1u<<ST_SKILL_FIGHTER)|(1u<<ST_SKILL_ENGINEER);
    assert(st_crew_count(&game)==2u && st_crew_valid(&game));
    assert(st_game_effective_skill(&game,ST_SKILL_FIGHTER)==7u);
    assert(st_game_effective_skill(&game,ST_SKILL_ENGINEER)==7u);
    wages=(uint16_t)st_crew_role_wage(ST_SKILL_FIGHTER)+st_crew_role_wage(ST_SKILL_ENGINEER);
    assert(st_crew_wages(&game)==wages);
    assert(st_game_purchase_ship(&game,ST_SHIP_GNAT)==ST_TRADE_NO_SLOT);
    assert(game.ship_type==7u && st_crew_count(&game)==2u && game.credits==1000u);

    st_save_store_slots(ram,&game);
    assert(st_save_load_slots(&restored,ram));
    assert(restored.services.crew_roles==game.services.crew_roles && st_crew_wages(&restored)==wages);

    destination=reachable_world(&game);
    assert(destination<ST_SYSTEMS);
    game.credits=wages-1u;
    restored=game;
    assert(st_game_travel(&game,destination)==ST_TRAVEL_NO_FUNDS);
    assert(!memcmp(&game,&restored,sizeof(game)));
    game.credits=wages;
    assert(st_game_travel(&game,destination)==ST_TRADE_OK);
    assert(game.credits==0u && game.current==destination && game.days==1u);
    assert(game.services.fees_paid==restored.services.fees_paid+wages);

    game.encounter.active=1u;
    assert(st_crew_dismiss(&game,ST_SKILL_ENGINEER)==ST_TRADE_UNAVAILABLE);
    game.encounter.active=0u;
    assert(st_crew_dismiss(&game,ST_SKILL_ENGINEER)==ST_TRADE_OK);
    assert(st_crew_count(&game)==1u && st_game_effective_skill(&game,ST_SKILL_ENGINEER)==5u);
    puts("PASS: new hiring stays unavailable and saves retain preview crew skills, wages and dismissal");
    return 0;
}
