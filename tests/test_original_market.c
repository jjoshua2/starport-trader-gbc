/* Regression tests for the extracted 1.2.2 market formulas. GPL-2.0-or-later. */
#include "original_market.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Independent 32-bit reference, retaining the original order of truncation. */
static int32_t standard_reference(uint8_t good,STWorldMarket w){
    const STGood *g=&st_goods[good];
    const STPolitics *p=&st_politics[w.politics];
    int32_t price=g->low_tech_price+(int32_t)w.tech*g->price_inc;
    assert(price>0 && price<=5000 && p->traders<=7);
    if((good==ST_GOOD_CRYSTALS && !p->crystals_ok) ||
       (good==ST_GOOD_BLASTERS && !p->blasters_ok))return 0;
    if(p->wanted_good==good)price=price*4/3;
    price=price*(100-2*p->traders)/100;
    price=price*(100-w.size)/100;
    if(w.resource>0){
        if(w.resource==g->cheap_resource)price=price*3/4;
        if(w.resource==g->expensive_resource)price=price*4/3;
    }
    return w.tech<g->tech_usage || price<0 ? 0 : price;
}

static void test_standard_prices(void){
    uint8_t good;
    STWorldMarket w={0};
    unsigned long checked=0;
    for(good=0;good<ST_GOODS;good++)
        for(w.politics=0;w.politics<ST_POLITICS;w.politics++)
            for(w.tech=0;w.tech<ST_TECH_LEVELS;w.tech++)
                for(w.resource=0;w.resource<13;w.resource++)
                    for(w.size=0;w.size<5;w.size++){
                        assert(st_standard_price(good,w)==standard_reference(good,w));
                        checked++;
                    }
    assert(checked==88400UL);
    assert(st_standard_price(ST_GOODS,(STWorldMarket){0})==0);
    assert(st_standard_price(ST_GOOD_WATER,(STWorldMarket){.politics=ST_POLITICS})==0);
    assert(st_standard_price(ST_GOOD_WATER,(STWorldMarket){.tech=ST_TECH_LEVELS})==0);
    assert(st_standard_price(ST_GOOD_WATER,(STWorldMarket){.resource=13})==0);
    assert(st_standard_price(ST_GOOD_WATER,(STWorldMarket){.size=5})==0);
    printf("PASS: %lu exact standard price reference comparisons\n",checked);
}

/* Independent 32-bit stock reference: exact pre-optimization formula. */
static int16_t stock_reference(uint8_t good,STWorldMarket w,uint8_t difficulty,uint8_t size,uint8_t roll,uint8_t plus,uint8_t minus){
    const STGood *g=&st_goods[good];
    const STPolitics *p=&st_politics[w.politics];
    int32_t diff=g->tech_top_production-(int32_t)w.tech,qty;
    if(w.tech<g->tech_production || (good==ST_GOOD_BLASTERS && !p->blasters_ok) ||
       (good==ST_GOOD_CRYSTALS && !p->crystals_ok))return 0;
    if(diff<0)diff=-diff;
    qty=(9+roll-diff)*(1+size);
    if(good==ST_GOOD_CRYSTALS || good==ST_GOOD_ROBOTS)qty=qty*(5-difficulty)/(6-difficulty)+1;
    if(g->cheap_resource>=0 && w.resource==g->cheap_resource)qty=qty*4/3;
    if(g->expensive_resource>=0 && w.resource==g->expensive_resource)qty=qty*3/4;
    if(g->double_price_status>=0 && w.status==g->double_price_status)qty/=5;
    qty+=minus-plus;
    return qty<0?0:(int16_t)qty;
}
int main(void) {
    uint8_t tech,gov,good,size,status,resource;
    unsigned long cases=0;
    STWorldMarket w={4,1,0,0,0};
    test_standard_prices();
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
                assert(price==st_price_from_standard(good,status,st_standard_price(good,m),0u,0u));
                {
                    uint16_t high=(uint16_t)(st_goods[good].variance-1);
                    int32_t standard=st_standard_price(good,m);
                    assert(st_price_after_event(good,m,high,0u)==st_price_from_standard(good,status,standard,high,0u));
                    assert(st_price_after_event(good,m,0u,high)==st_price_from_standard(good,status,standard,0u,high));
                    assert(st_price_from_standard(good,status,standard,high+1u,0u)==0);
                }
                assert(st_sell_price(price,1)<=price);
                assert(st_initial_stock(good,m,2,2,4,9,0)>=0);
                ++cases;
            }
    assert(cases==7840UL);
    /* All legal stock-formula inputs with distinct resource/status effects.
     * Include all governments, tech, sizes, difficulties, quantity rolls
     * and every possible net drift (-9..9). Other resource/status values
     * have identical arithmetic. */
    {
        uint8_t difficulty,roll,mode,event,drift;
        unsigned long checked=0;
        for(good=0;good<ST_GOODS;good++)
            for(gov=0;gov<ST_POLITICS;gov++)
                for(tech=0;tech<ST_TECH_LEVELS;tech++)
                    for(size=0;size<5;size++)
                        for(difficulty=0;difficulty<ST_DIFFICULTIES;difficulty++)
                            for(roll=0;roll<5;roll++)
                                for(mode=0;mode<3;mode++)
                                    for(event=0;event<2;event++){
                                        STWorldMarket m={tech,gov,event?(uint8_t)st_goods[good].double_price_status:0u,0u,size};
                                        if(mode==1 && st_goods[good].cheap_resource>=0)m.resource=(uint8_t)st_goods[good].cheap_resource;
                                        if(mode==2 && st_goods[good].expensive_resource>=0)m.resource=(uint8_t)st_goods[good].expensive_resource;
                                        for(drift=0;drift<19u;drift++){
                                            uint8_t plus=drift<9u?(uint8_t)(9u-drift):0u;
                                            uint8_t minus=drift>9u?(uint8_t)(drift-9u):0u;
                                            int16_t expected=stock_reference(good,m,difficulty,size,roll,plus,minus);
                                            assert(st_initial_stock(good,m,difficulty,size,roll,plus,minus)==expected);
#ifndef ST_STOCK_KERNEL_REFERENCE
                                            if(tech>=st_goods[good].tech_production &&
                                               (good!=ST_GOOD_CRYSTALS || st_politics[gov].crystals_ok) &&
                                               (good!=ST_GOOD_BLASTERS || st_politics[gov].blasters_ok))
                                                assert(st_stock_for_allowed(&st_goods[good],&m,difficulty,size,roll,
                                                    (int8_t)((int16_t)minus-plus),good==ST_GOOD_CRYSTALS || good==ST_GOOD_ROBOTS)==expected);
#endif
                                            checked++;
                                        }
                                    }
        printf("PASS: %lu exact stock reference comparisons\n",checked);
    }
    puts("PASS: 7840 market invariant cases and named regression checks");
    return 0;
}
