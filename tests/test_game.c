/* Portable core trading/travel regression tests for the current alpha. */
#include "game.h"
#include "bank_rules.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame game, clean;

static void test_cargo_recycling(void){
    STSystem *port;
    assert(st_game_new(&game,384109UL,2u));
    port=&game.galaxy.systems[game.current];
    game.sell_price[ST_GOOD_ROBOTS]=0u;
    game.cargo[ST_GOOD_ROBOTS]=3u;
    game.cost_basis[ST_GOOD_ROBOTS]=803u;
    game.cargo[ST_GOOD_WATER]=2u;
    game.cost_basis[ST_GOOD_WATER]=21u;
    clean=game;
    assert(st_game_recycle_cargo(&game,ST_GOODS,1u)==ST_TRADE_NONE);
    assert(st_game_recycle_cargo(&game,ST_GOOD_ROBOTS,0u)==ST_TRADE_NONE);
    assert(st_game_recycle_cargo(&game,ST_GOOD_FURS,1u)==ST_TRADE_NONE);
    game.encounter.active=1u;
    assert(st_game_recycle_cargo(&game,ST_GOOD_ROBOTS,1u)==ST_TRADE_NONE);
    game.encounter.active=0u;
    assert(memcmp(&game,&clean,sizeof(game))==0);

    assert(st_game_recycle_cargo(&game,ST_GOOD_ROBOTS,1u)==ST_TRADE_OK);
    assert(game.credits==clean.credits && game.police_score==clean.police_score);
    assert(port->stock[ST_GOOD_ROBOTS]==clean.galaxy.systems[clean.current].stock[ST_GOOD_ROBOTS]);
    assert(game.cargo[ST_GOOD_ROBOTS]==2u && game.cost_basis[ST_GOOD_ROBOTS]==535u);
    assert(game.cargo[ST_GOOD_WATER]==2u && game.cost_basis[ST_GOOD_WATER]==21u);
    assert(st_game_hold(&game)==4u);

    assert(st_game_recycle_cargo(&game,ST_GOOD_ROBOTS,5u)==ST_TRADE_OK);
    assert(!game.cargo[ST_GOOD_ROBOTS] && !game.cost_basis[ST_GOOD_ROBOTS]);
    assert(st_game_hold(&game)==2u);
}
static void test_warp_effects(void){
    uint8_t difficulty,day,exit;
    for(difficulty=0u;difficulty<ST_DIFFICULTIES;difficulty++){
        int16_t expected=-7;
        assert(st_game_new(&game,384109UL,difficulty));
        game.current=game.galaxy.wormholes[0];
        game.police_score=expected;
        for(day=1u;day<=9u;day++){
            if(expected< -5 && (difficulty<=2u || day%difficulty==0u))++expected;
            assert(st_game_travel(&game,game.galaxy.wormholes[day%ST_WORMHOLES])==ST_TRADE_OK);
            assert(game.police_score==expected);
        }
    }

    assert(st_game_new(&game,384109UL,2u));
    game.galaxy.systems[game.current].market.tech=7u;
    game.credits=200000UL;
    assert(st_game_purchase_ship(&game,4u)==ST_TRADE_OK);
    assert(st_game_buy_equipment(&game,ST_EQUIP_SHIELD,0u)==ST_TRADE_OK);
    assert(st_game_buy_equipment(&game,ST_EQUIP_SHIELD,1u)==ST_TRADE_OK);
    game.current=game.galaxy.wormholes[0];
    exit=game.galaxy.wormholes[1];
    game.days=2u;
    game.police_score=1;
    game.shield_strength[0]=0u;
    game.shield_strength[1]=21u;
    game.credits=0u;
    assert(st_game_travel(&game,exit)==ST_TRAVEL_NO_FUNDS);
    assert(game.police_score==1 && game.days==2u);
    assert(!game.shield_strength[0] && game.shield_strength[1]==21u);
    game.credits=1000u;
    assert(st_game_travel(&game,exit)==ST_TRADE_OK && game.police_score==2);
    assert(game.shield_strength[0]==st_shields[0].power);
    assert(game.shield_strength[1]==st_shields[1].power);
    assert(!game.shield_strength[2]);

    game.police_score=-6;
    clean=game;
    clean.police_score=-5;
    exit=game.galaxy.wormholes[2];
    assert(st_game_travel(&game,exit)==ST_TRADE_OK && game.police_score==-5);
    assert(st_game_travel(&clean,exit)==ST_TRADE_OK);
    assert(memcmp(clean.sell_price,game.sell_price,sizeof(game.sell_price))==0);
}

static void test_return_beacon(void){
    uint8_t home, distant;

    assert(st_game_new(&game,384109UL,2u));
    home=game.galaxy.wormholes[0];
    game.current=home;
    assert(st_game_beacon_destination(&game)==ST_SYSTEMS);
    assert(st_game_beacon_jump(&game)==ST_TRAVEL_INVALID);
    assert(st_game_track_port(&game));
    assert(!st_game_track_port(&game));
    assert(st_game_beacon_jump(&game)==ST_TRAVEL_INVALID);
    for(distant=0u;distant<ST_SYSTEMS;++distant)
        if(st_travel_distance(&game.galaxy.systems[distant],&game.galaxy.systems[home])>
           st_game_fuel_tanks(&game) && !st_is_wormhole_route(&game.galaxy,distant,home))break;
    assert(distant<ST_SYSTEMS);
    game.current=distant;
    game.fuel=0u;
    game.debt=ST_BANK_MAX_DEBT_FOR_TRAVEL+1u;
    clean=game;
    assert(st_game_travel(&game,home)==ST_TRAVEL_TOO_FAR);
    assert(st_game_beacon_jump(&game)==ST_TRAVEL_DEBT_LIMIT);
    assert(!memcmp(&game,&clean,sizeof(game)));
    game.debt=200u;
    game.credits=ST_BEACON_FEE-1u;
    clean=game;
    assert(st_game_beacon_jump(&game)==ST_TRAVEL_NO_FUNDS);
    assert(!memcmp(&game,&clean,sizeof(game)));

    game.credits=ST_BEACON_FEE+100u;
    game.police_score=-7;
    assert(st_game_beacon_jump(&game)==ST_TRADE_OK);
    assert(game.current==home && game.days==1u && !game.fuel);
    assert(game.beacon_arrival && st_game_beacon_destination(&game)==ST_SYSTEMS);
    assert(game.police_score==-6 && game.credits==80u && game.debt==200u);
    assert(st_game_beacon_jump(&game)==ST_TRAVEL_INVALID);
    assert(st_game_travel(&game,game.galaxy.wormholes[1])==ST_TRADE_OK);
    assert(!game.beacon_arrival);
}

int main(void){
    uint8_t i,j,destination=ST_SYSTEMS,good=ST_GOODS;
    uint8_t oldfuel,distance=0u;
    uint16_t previous_stock,oldcargo,oldprice;
    uint32_t previous_cash;
    assert(!st_game_new(&game,1UL,ST_DIFFICULTIES));
    assert(st_game_new(&game,0x1234ABCDUL,2));
    assert(game.credits==1000UL && game.days==0);
    assert(game.fuel==14 && game.current<120 && st_game_hold(&game)==0);
    assert(st_reachable_count(&game.galaxy,game.current,14)>=3);
    assert(st_game_travel(&game,game.current)==ST_TRAVEL_INVALID);
    assert(st_game_buy(&game,ST_GOODS,1)==ST_TRADE_NONE);
    assert(st_game_buy(&game,0,0)==ST_TRADE_NONE);
    for(i=0;i<ST_GOODS;i++)
       if(game.buy_price[i]>0 && game.buy_price[i]<=game.credits &&
          game.galaxy.systems[game.current].stock[i]>0){good=i;break;}
    assert(good<ST_GOODS);
    previous_cash=game.credits;
    previous_stock=game.galaxy.systems[game.current].stock[good];
    oldprice=game.buy_price[good];
    assert(st_game_buy(&game,good,1)==ST_TRADE_OK);
    assert(game.credits==previous_cash-oldprice);
    assert(st_game_hold(&game)==1 && game.cargo[good]==1);
    assert(game.galaxy.systems[game.current].stock[good]==previous_stock-1);
    assert(st_game_sell(&game,good,1)==ST_TRADE_OK);
    assert(st_game_hold(&game)==0 && game.cargo[good]==0);
    assert(st_game_sell(&game,good,1)==ST_TRADE_NONE);
    assert(st_game_refuel(&game,1)==ST_TRADE_NONE);
    for(j=0;j<ST_SYSTEMS;j++){
       uint8_t d=st_travel_distance(&game.galaxy.systems[game.current],
                                    &game.galaxy.systems[j]);
       if(j!=game.current && d>0 && d<=game.fuel &&
          !st_is_wormhole_route(&game.galaxy,game.current,j)){
           destination=j;
           distance=d;
           break;
       }
    }
    assert(destination<ST_SYSTEMS);
    previous_cash=game.credits;
    oldfuel=game.fuel;
    assert(st_game_travel(&game,destination)==ST_TRADE_OK);
    assert(game.days==1 && game.current==destination);
    assert(game.credits==previous_cash);
    assert(game.fuel==oldfuel-distance);
    assert(game.galaxy.systems[destination].market.tech<8);
    assert(st_game_refuel(&game,1)==ST_TRADE_OK);
    assert(game.fuel==oldfuel-distance+1u);
    /* Original one-way Gnat wormhole fee is 25 * 2 = 50 credits. */
    game.current=game.galaxy.wormholes[0];
    destination=game.galaxy.wormholes[1];
    oldfuel=0;game.fuel=oldfuel;game.credits=1000;
    previous_cash=game.credits;
    assert(st_game_travel(&game,destination)==ST_TRADE_OK);
    assert(game.credits==previous_cash-ST_WORMHOLE_TAX);
    assert(game.fuel==0);
    assert(game.days==2);
    assert(!st_is_wormhole_route(&game.galaxy,destination,game.galaxy.wormholes[0]));
    game.credits=0;
    assert(st_game_refuel(&game,1)==ST_TRADE_NO_FUNDS);
    oldcargo=(uint16_t)st_game_hold(&game);
    assert(oldcargo==0);
    test_cargo_recycling();
    test_warp_effects();
    test_return_beacon();
    puts("PASS: trading, cargo recycling, fuel, warp effects and one-use return beacon");
    return 0;
}
