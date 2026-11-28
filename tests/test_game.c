/* Portable end-to-end tests for current Gnat-only economy/travel module. */
#include "game.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame game;
int main(void){
    uint8_t i,j,destination=ST_SYSTEMS,good=ST_GOODS;
    uint8_t oldfuel;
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
       uint8_t d=st_rounded_distance(&game.galaxy.systems[game.current],
                                    &game.galaxy.systems[j]);
       if(j!=game.current && d>0 && d<=game.fuel){destination=j;break;}
    }
    assert(destination<ST_SYSTEMS);
    previous_cash=game.credits;
    oldfuel=game.fuel;
    assert(st_game_travel(&game,destination)==ST_TRADE_OK);
    assert(game.days==1 && game.current==destination);
    assert(game.credits==previous_cash);
    assert(game.fuel<oldfuel);
    assert(game.galaxy.systems[destination].market.tech<8);
    assert(st_game_refuel(&game,1)==ST_TRADE_OK);
    assert(game.fuel==oldfuel-st_rounded_distance(
       &game.galaxy.systems[game.current],
       &game.galaxy.systems[game.current]) + 1 || game.fuel<=14);
    /* Original one-way ring: valid even with empty fuel, subject to 700 credit tax. */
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
    puts("PASS: Gnat buy/sell, stock, fuel, credits, 120-world travel and wormhole taxes");
    return 0;
}
