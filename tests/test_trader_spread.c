#include "game.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g;
static void test_record_quotes(void){
    uint16_t original[ST_GOODS],buy[ST_GOODS],penalized[ST_GOODS],stock[ST_GOODS];
    uint32_t rng;
    uint8_t i;
    int32_t expected,base;
    assert(st_game_new(&g,0x55667788UL,2u));
    memcpy(original,g.sell_price,sizeof(original));
    memcpy(buy,g.buy_price,sizeof(buy));
    memcpy(stock,g.galaxy.systems[g.current].stock,sizeof(stock));
    rng=g.galaxy.rng_state;
    st_game_set_police_score(&g,-5);
    assert(!memcmp(original,g.sell_price,sizeof(original)));
    assert(!memcmp(buy,g.buy_price,sizeof(buy)));
    st_game_set_police_score(&g,-6);
    assert(g.police_score==-6);
    for(i=0;i<ST_GOODS;i++){
        penalized[i]=(uint16_t)((uint32_t)original[i]*90u/100u);
        assert(g.sell_price[i]==penalized[i]);
        base=(int32_t)penalized[i]*100L/90L;
        expected=base*(113-g.trader_skill)/100L;
        if(expected<=penalized[i])expected=penalized[i]+1L;
        assert(g.buy_price[i]==(buy[i]?(uint16_t)expected:0u));
    }
    st_game_set_police_score(&g,-20);
    assert(!memcmp(penalized,g.sell_price,sizeof(penalized)));
    st_game_set_police_score(&g,-5);
    assert(g.police_score==-5);
    for(i=0;i<ST_GOODS;i++){
        /* Original Skill.c restores via integer division, not a new roll. */
        base=(int32_t)penalized[i]*100L/90L;
        assert(g.sell_price[i]==base);
        expected=base*(113-g.trader_skill)/100L;
        if(expected<=base)expected=base+1L;
        assert(g.buy_price[i]==(buy[i]?(uint16_t)expected:0u));
    }
    assert(g.galaxy.rng_state==rng);
    assert(!memcmp(stock,g.galaxy.systems[g.current].stock,sizeof(stock)));
}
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
    test_record_quotes();
    puts("PASS: original trader-skill buy premium, tech restrictions, large-credit cargo and record quote refresh");
    return 0;
}
