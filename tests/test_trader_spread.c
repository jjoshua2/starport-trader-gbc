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
    uint8_t cycle;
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
        base=original[i];
        expected=base*(113-g.trader_skill)/100L;
        if(expected<=penalized[i])expected=penalized[i]+1L;
        assert(g.buy_price[i]==(buy[i]?(uint16_t)expected:0u));
    }
    st_game_set_police_score(&g,-20);
    assert(!memcmp(penalized,g.sell_price,sizeof(penalized)));
    st_game_set_police_score(&g,-5);
    assert(g.police_score==-5);
    for(i=0;i<ST_GOODS;i++){
        /* Restoring the exact original quote prevents a rounding ratchet. */
        base=original[i];
        assert(g.sell_price[i]==base);
        expected=base*(113-g.trader_skill)/100L;
        if(expected<=base)expected=base+1L;
        assert(g.buy_price[i]==(buy[i]?(uint16_t)expected:0u));
    }
    for(cycle=0u;cycle<100u;cycle++){
        st_game_set_police_score(&g,-6);
        assert(!memcmp(penalized,g.sell_price,sizeof(penalized)));
        st_game_set_police_score(&g,-5);
        assert(!memcmp(original,g.sell_price,sizeof(original)));
        assert(!memcmp(buy,g.buy_price,sizeof(buy)));
    }
    assert(!g.criminal_quote_bits && g.galaxy.rng_state==rng);
    assert(!memcmp(stock,g.galaxy.systems[g.current].stock,sizeof(stock)));
}
static void test_all_rounding_residues(void){
    uint8_t i;
    assert(st_game_new(&g,1234UL,2u));
    for(i=0u;i<ST_GOODS;i++){
        g.sell_price[i]=(uint16_t)(100u+i);
        g.buy_price[i]=(uint16_t)(110u+i);
    }
    st_game_set_police_score(&g,-6);
    assert(g.criminal_quote_bits==2u);
    for(i=0u;i<ST_GOODS;i++)assert(g.sell_price[i]==(uint16_t)((100u+i)*9u/10u));
    st_game_set_police_score(&g,-5);
    for(i=0u;i<ST_GOODS;i++)assert(g.sell_price[i]==100u+i);
    /* A quote of 1 maps to 0 but remains distinguishable from unavailable. */
    g.sell_price[0]=1u;g.sell_price[1]=0u;g.buy_price[1]=0u;
    st_game_set_police_score(&g,-6);
    assert(!g.sell_price[0] && !g.sell_price[1] && (g.criminal_quote_bits&1u));
    st_game_set_police_score(&g,0);
    assert(g.sell_price[0]==1u && !g.sell_price[1] && !g.buy_price[1]);
}
static void test_all_quote_roundings(void){
    uint16_t base;
    uint8_t i,cycle;
    assert(st_game_new(&g,0x55667788UL,2u));
    for(base=0u;base<10000u;base+=10u){
        for(i=0u;i<ST_GOODS;i++){
            g.sell_price[i]=(uint16_t)(base+i);
            g.buy_price[i]=(uint16_t)(base+i+1u);
        }
        for(cycle=0u;cycle<3u;cycle++){
            st_game_set_police_score(&g,-6);
            for(i=0u;i<ST_GOODS;i++)
                assert(g.sell_price[i]==((uint32_t)(base+i)*9UL)/10UL);
            st_game_set_police_score(&g,-5);
            for(i=0u;i<ST_GOODS;i++)assert(g.sell_price[i]==base+i);
        }
    }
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
    test_all_rounding_residues();
    test_all_quote_roundings();
    puts("PASS: original trader-skill buy premium, tech restrictions, large-credit cargo and record quote refresh");
    return 0;
}
