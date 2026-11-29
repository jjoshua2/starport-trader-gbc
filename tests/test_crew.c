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
    STCrewOffer offer;

    assert(st_game_new(&game,123123UL,2u));
    assert(st_crew_valid(&game) && !st_crew_capacity(game.ship_type));
    game.galaxy.systems[game.current].market.tech=7u;
    restored=game;
    assert(st_crew_hire(&game,ST_SKILL_PILOT)==ST_TRADE_NO_SLOT);
    assert(st_crew_hire(&game,ST_CREW_ROLES)==ST_TRADE_UNAVAILABLE);
    assert(!memcmp(&game,&restored,sizeof(game)));

    game.credits=200000UL;
    assert(st_game_purchase_ship(&game,7u)==ST_TRADE_OK);
    assert(st_crew_capacity(game.ship_type)==2u);

    memcpy(initial_buys,game.buy_price,sizeof(initial_buys));
    restored=game;

    /* This saved roster represents a trader signed in the expanded preview. */
    game.services.crew_roles=1u<<ST_SKILL_TRADER;
    game.services.fees_paid=st_crew_role_wage(ST_SKILL_TRADER);
    st_crew_refresh(&game);
    st_save_store_slots(ram,&game);
    assert(st_save_load_slots(&game,ram));
    st_crew_describe(&game,ST_SKILL_TRADER,&offer);
    assert(!strcmp(offer.name,"Reserve contract") && offer.bonus==2u && offer.wage==22u);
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
    st_crew_describe(&game,ST_SKILL_TRADER,&offer);
    assert(!strcmp(offer.name,"Mara Quill") && offer.bonus==2u && offer.wage==25u);
    game.credits=24u;
    restored=game;
    assert(st_crew_hire(&game,ST_SKILL_TRADER)==ST_TRADE_NO_FUNDS);
    assert(!memcmp(&game,&restored,sizeof(game)));
    game.credits=25u;
    assert(st_crew_hire(&game,ST_SKILL_TRADER)==ST_TRADE_OK);
    assert(game.credits==25u && game.trader_skill==7u && st_crew_wages(&game)==25u);
    assert(st_crew_hire(&game,ST_SKILL_TRADER)==ST_TRADE_NONE);
    assert(st_crew_dismiss(&game,ST_SKILL_TRADER)==ST_TRADE_OK);
    assert(!game.services.crew_specialists && game.trader_skill==5u);

    game.galaxy.systems[game.current].market.tech=3u;
    assert(st_crew_candidate_at_port(&game,(uint8_t)((game.current+3u)%ST_CREW_ROLES)));
    assert(!st_crew_candidate_at_port(&game,(uint8_t)((game.current+4u)%ST_CREW_ROLES)));
    restored=game;
    assert(st_crew_hire(&game,(uint8_t)((game.current+4u)%ST_CREW_ROLES))==ST_TRADE_UNAVAILABLE);
    assert(!memcmp(&game,&restored,sizeof(game)));
    game.galaxy.systems[game.current].market.tech=7u;

    game.credits=1000u;
    assert(st_crew_hire(&game,ST_SKILL_FIGHTER)==ST_TRADE_OK);
    assert(st_crew_hire(&game,ST_SKILL_ENGINEER)==ST_TRADE_OK);
    assert(st_crew_count(&game)==2u && st_crew_valid(&game));
    assert(st_game_effective_skill(&game,ST_SKILL_FIGHTER)==9u);
    assert(st_game_effective_skill(&game,ST_SKILL_ENGINEER)==8u);
    wages=st_crew_wages(&game);
    assert(wages==72u && game.credits==1000u);
    assert(st_crew_hire(&game,ST_SKILL_PILOT)==ST_TRADE_NO_SLOT);
    assert(st_game_purchase_ship(&game,ST_SHIP_GNAT)==ST_TRADE_NO_SLOT);
    assert(game.ship_type==7u && st_crew_count(&game)==2u && game.credits==1000u);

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
    puts("PASS: named specialists, hiring limits, warp wages and legacy crew contracts");
    return 0;
}
