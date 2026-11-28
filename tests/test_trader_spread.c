#include "game.h"
#include <assert.h>
#include <stdio.h>
static STGame g;
int main(void){
    uint8_t i;
    uint16_t p;
    int32_t expected;
    assert(st_game_new(&g,0x55667788UL,2));
    for(i=0;i<ST_GOODS;i++){
        uint16_t sell=g.sell_price[i],buy=g.buy_price[i];
        if(!sell || g.galaxy.systems[g.current].market.tech<st_goods[i].tech_production){
           assert(buy==0);
           continue;
        }
        expected=((int32_t)sell*(113-g.trader_skill))/100;
        if(expected<=sell)expected=sell+1;
        assert(buy==(uint16_t)expected);
    }
    /* Regression: large-credit / price quotient used to overflow uint16_t. */
    g.galaxy.systems[g.current].stock[ST_GOOD_WATER]=1000;
    p=g.buy_price[ST_GOOD_WATER];
    assert(p>0);
    g.credits=(uint32_t)p*65536UL;
    assert(st_game_buy(&g,ST_GOOD_WATER,15)==ST_TRADE_OK);
    assert(g.cargo[ST_GOOD_WATER]==15);
    assert(st_game_hold(&g)==15);
    puts("PASS: original trader-skill buy premium, tech restrictions, and large-credit cargo");
    return 0;
}
