/* Regression tests for the extracted 1.2.2 market formulas. GPL-2.0-or-later. */
#include "original_market.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    uint8_t tech,gov,good,size,status,resource;
    unsigned long cases=0;
    STWorldMarket w={4,1,0,0,0};
    assert(st_standard_price(ST_GOOD_WATER,w)==36);
    assert(st_standard_price(ST_GOOD_ORE,w)==492);
    assert(st_standard_price(ST_GOOD_FOOD,w)==103);
    assert(st_standard_price(ST_GOOD_ROBOTS,w)==3784);
    assert(strcmp(st_goods[1].name,"Furs")==0);
    assert(strcmp(st_goods[5].name,"Blasters")==0);
    assert(strcmp(st_goods[8].name,"Alien Crystals")==0);
    assert(st_goods[5].low_tech_price==1250);
    assert(st_goods[8].low_tech_price==3500);
    assert(st_goods[8].variance==150);
    w.tech=7;w.politics=5;
    assert(st_standard_price(ST_GOOD_BLASTERS,w)==0);
    assert(st_standard_price(ST_GOOD_CRYSTALS,w)==0);
    w.politics=12;
    assert(st_standard_price(ST_GOOD_BLASTERS,w)==0);
    assert(st_standard_price(ST_GOOD_CRYSTALS,w)>0);
    w.tech=4;w.politics=1;w.status=ST_STATUS_WAR;w.resource=0;
    assert(st_price_after_event(ST_GOOD_ORE,w,0,0)==738);
    assert(st_price_after_event(ST_GOOD_ORE,w,9,0)==747);
    assert(st_sell_price(101,1)==90);
    assert(st_sell_price(101,0)==101);
    assert(st_initial_stock(ST_GOOD_ROBOTS,w,2,4,0,0,0)==0);
    assert(st_initial_stock(ST_GOOD_WATER,w,2,4,0,0,0)==35);
    w.status=ST_STATUS_DROUGHT;
    assert(st_initial_stock(ST_GOOD_WATER,w,2,4,0,0,0)==7);
    for(gov=0;gov<ST_POLITICS;gov++)
        for(tech=0;tech<ST_TECH_LEVELS;tech++)
            for(good=0;good<ST_GOODS;good++)
                for(size=0;size<5;size++){
                    STWorldMarket m={tech,gov,0,0,size};
                    int32_t price=st_standard_price(good,m);
                    assert(price>=0 && price<100000);
                    if(tech < st_goods[good].tech_usage) assert(price==0);
                    if((good==ST_GOOD_BLASTERS && !st_politics[gov].blasters_ok)||
                       (good==ST_GOOD_CRYSTALS && !st_politics[gov].crystals_ok))
                        assert(price==0);
                    ++cases;
                }
    for(status=0;status<8;status++)
        for(resource=0;resource<13;resource++)
            for(good=0;good<ST_GOODS;good++){
                STWorldMarket m={7,7,status,resource,2};
                int32_t price=st_price_after_event(good,m,0,0);
                assert(price>=0);
                assert(st_sell_price(price,1)<=price);
                assert(st_initial_stock(good,m,2,2,4,9,0)>=0);
                ++cases;
            }
    assert(cases==7840UL);
    puts("PASS: 7840 market invariant cases and named regression checks");
    return 0;
}
