/* Ported arithmetic and constants from:
 * Space Trader 1.2.2, Src/Global.c and Src/Traveler.c.
 * Original Copyright (C) 2000-2005 Pieter Spronck.
 * SPDX-License-Identifier: GPL-2.0-or-later
 * This is an extracted market slice, NOT the complete Palm game.
 */
#include "original_market.h"

const STGood st_goods[ST_GOODS] = {
    { "Water", 0, 0, 2, 30, 3, 4, 3, 4, 3, 30, 50, 1 },
    { "Furs", 0, 0, 0, 250, 10, 10, 5, 7, 8, 230, 280, 5 },
    { "Food", 1, 0, 1, 100, 5, 5, 6, 5, 6, 90, 160, 5 },
    { "Ore", 2, 2, 3, 350, 20, 10, 1, 1, 2, 350, 420, 10 },
    { "Games", 3, 1, 6, 250, -10, 5, 4, 11, -1, 160, 270, 5 },
    { "Blasters", 3, 1, 5, 1250, -75, 100, 1, 12, -1, 600, 1100, 25 },
    { "Medicine", 4, 1, 6, 650, -20, 10, 2, 10, -1, 400, 700, 25 },
    { "Machines", 4, 3, 5, 900, -30, 5, 7, -1, -1, 600, 800, 25 },
    { "Alien Crystals", 5, 0, 5, 3500, -125, 150, 4, 9, -1, 2000, 3000, 50 },
    { "Robots", 6, 4, 7, 5000, -150, 100, 7, -1, -1, 3500, 5000, 100 }
};

const STPolitics st_politics[ST_POLITICS] = {
    { "Anarchy", 0, 0, 7, 1, 0, 5, 7, 1, 1, 2 },
    { "Capitalist State", 2, 3, 2, 7, 4, 7, 1, 1, 1, 3 },
    { "Communist State", 6, 6, 4, 4, 1, 5, 5, 1, 1, -1 },
    { "Confederacy", 5, 4, 3, 5, 1, 6, 3, 1, 1, 4 },
    { "Corporate State", 2, 6, 2, 7, 4, 7, 2, 1, 1, 9 },
    { "Cybernetic State", 0, 7, 7, 5, 6, 7, 0, 0, 0, 3 },
    { "Democracy", 4, 3, 2, 5, 3, 7, 2, 1, 1, 4 },
    { "Dictatorship", 3, 4, 5, 3, 0, 7, 2, 1, 1, -1 },
    { "Fascist State", 7, 7, 7, 1, 4, 7, 0, 0, 1, 7 },
    { "Feudal State", 1, 1, 6, 2, 0, 3, 6, 1, 1, 5 },
    { "Military State", 7, 7, 0, 6, 2, 7, 0, 0, 1, 9 },
    { "Monarchy", 3, 4, 3, 4, 0, 5, 4, 1, 1, 6 },
    { "Pacifist State", 7, 2, 1, 5, 0, 3, 1, 1, 0, -1 },
    { "Socialist State", 4, 2, 5, 3, 0, 5, 6, 1, 1, -1 },
    { "State of Satori", 0, 1, 1, 1, 0, 1, 0, 0, 0, -1 },
    { "Technocracy", 1, 6, 3, 6, 4, 7, 2, 1, 1, 0 },
    { "Theocracy", 5, 6, 1, 4, 0, 4, 0, 1, 1, 8 }
};

int32_t st_standard_price(uint8_t good, STWorldMarket w) {
    const STGood *g;
    const STPolitics *p;
    uint16_t price;
    if(good >= ST_GOODS || w.politics >= ST_POLITICS ||
       w.tech >= ST_TECH_LEVELS || w.size >= 5 || w.resource >= 13)
        return 0;
    g = &st_goods[good]; p = &st_politics[w.politics];
    if(w.tech < g->tech_usage ||
       (good == ST_GOOD_CRYSTALS && !p->crystals_ok) ||
       (good == ST_GOOD_BLASTERS && !p->blasters_ok)) return 0;
    /* The original tables give positive base prices <= 5000 and at
     * most 6666 after demand. Subtract each rounded-up discount to
     * preserve both truncations without a 32-bit product or divide.
     * The largest numerator is bounded by 6666 * 7 + 49 = 46711. */
    price = (uint16_t)(g->low_tech_price + (int16_t)w.tech * g->price_inc);
    if(p->wanted_good == good) price += price / 3u;
    price -= (price * p->traders + 49u) / 50u;
    if(w.size) price -= (price * w.size + 99u) / 100u;
    if(w.resource > 0) {
        if(g->cheap_resource >= 0 && w.resource == g->cheap_resource) price = price * 3u / 4u;
        if(g->expensive_resource >= 0 && w.resource == g->expensive_resource) price += price / 3u;
    }
    return price;
}
/* Reuse the already calculated standard quote when a caller has it.
 * Bounds and rounding are unchanged; the input price must be the result
 * of st_standard_price for this good/world. */
int32_t st_price_from_standard(uint8_t good,uint8_t status,int32_t price,
                              uint16_t first_roll,uint16_t second_roll){
    if(good>=ST_GOODS || first_roll >= (uint16_t)st_goods[good].variance ||
       second_roll >= (uint16_t)st_goods[good].variance || price<=0)return 0;
    if(st_goods[good].double_price_status>=0 && status==st_goods[good].double_price_status)
        price=(price*3)>>1;
    price+=(int32_t)first_roll-second_roll;
    return price>0?price:0;
}
#if !defined(__SDCC) || !defined(ST_ACHIEVEMENT_REVIEW) || defined(ST_HEADROOM_REFERENCE)
int32_t st_price_after_event(uint8_t good, STWorldMarket w,
                             uint16_t first_roll, uint16_t second_roll) {
    if(good>=ST_GOODS || first_roll >= (uint16_t)st_goods[good].variance ||
       second_roll >= (uint16_t)st_goods[good].variance)return 0;
    return st_price_from_standard(good,w.status,st_standard_price(good,w),first_roll,second_roll);
}
#endif
#if !defined(__SDCC) || !defined(ST_ACHIEVEMENT_REVIEW)
int32_t st_sell_price(int32_t price, uint8_t criminal_below_dubious) {
    if(price <= 0) return 0;
    return criminal_below_dubious ? price * 90 / 100 : price;
}
#endif
/* Generated stocks have already passed the world/commodity eligibility
 * check. All intermediates before drift fit in a byte (base <=65, rare
 * adjustment <=66, resource bonus <=88); signed result fits in int16.
 * Use a padded 16-entry row for each size to avoid software multiply.
 */
#ifndef ST_STOCK_KERNEL_REFERENCE
static const uint8_t stock_base[80]={
    0u,1u,2u,3u,4u,5u,6u,7u,8u,9u,10u,11u,12u,13u,14u,15u,
    0u,2u,4u,6u,8u,10u,12u,14u,16u,18u,20u,22u,24u,26u,28u,30u,
    0u,3u,6u,9u,12u,15u,18u,21u,24u,27u,30u,33u,36u,39u,42u,45u,
    0u,4u,8u,12u,16u,20u,24u,28u,32u,36u,40u,44u,48u,52u,56u,60u,
    0u,5u,10u,15u,20u,25u,30u,35u,40u,45u,50u,55u,60u,65u,70u,75u,
};
uint8_t st_stock_for_allowed(const STGood *g,const STWorldMarket *w,
                             uint8_t difficulty,uint8_t size,uint8_t roll,
                             int8_t drift,uint8_t rare){
    uint8_t diff=g->tech_top_production>=w->tech?
        g->tech_top_production-w->tech:w->tech-g->tech_top_production;
    uint8_t qty=stock_base[(uint8_t)((size<<4)+(9u+roll-diff))];
    int16_t result;
    if(rare){
        uint8_t den=6u-difficulty;
        /* floor(q*(den-1)/den)+1 = q-ceil(q/den)+1 */
        qty=(uint8_t)(qty-(qty+den-1u)/den+1u);
    }
    if(w->resource==(uint8_t)g->cheap_resource)qty=(uint8_t)(qty+qty/3u);
    if(w->resource==(uint8_t)g->expensive_resource)qty=(uint8_t)((qty*3u)>>2);
    if(w->status==(uint8_t)g->double_price_status && g->double_price_status>=0)
        qty/=5u;
    result=(int16_t)qty+drift;
    return result<0?0u:(uint8_t)result;
}
#endif

int16_t st_initial_stock(uint8_t good, STWorldMarket w, uint8_t difficulty,
                         uint8_t world_size,
                         uint8_t random0_to_4, uint8_t random1_to_9,
                         uint8_t random2_to_9) {
    const STGood *g;
    const STPolitics *p;
#ifdef ST_STOCK_KERNEL_REFERENCE
    uint16_t qty;
    uint8_t diff;
    int16_t result;
#endif
    if(good >= ST_GOODS || w.politics >= ST_POLITICS ||
       w.tech >= ST_TECH_LEVELS || w.resource >= 13 ||
       difficulty >= ST_DIFFICULTIES || world_size >= 5 ||
       random0_to_4 >= 5 || random1_to_9 >= 10 || random2_to_9 >= 10)
       return 0;
    g=&st_goods[good]; p=&st_politics[w.politics];
    if((good == ST_GOOD_CRYSTALS && !p->crystals_ok) ||
       (good == ST_GOOD_BLASTERS && !p->blasters_ok) || w.tech < g->tech_production)
        return 0;
#ifndef ST_STOCK_KERNEL_REFERENCE
    return st_stock_for_allowed(g,&w,difficulty,world_size,random0_to_4,
        (int8_t)((int16_t)random2_to_9-random1_to_9),
        good==ST_GOOD_CRYSTALS || good==ST_GOOD_ROBOTS);
#else
    /* With valid tech 0..7 and original top-production table, diff<=7.
     * Base stock is 2..65, and every intermediate (including the rare
     * numerator <=325) fits in 16 bits. Avoid software 32-bit arithmetic
     * on the Game Boy CPU without changing truncation or draw order. */
    diff = g->tech_top_production>=w.tech ?
        g->tech_top_production-w.tech : w.tech-g->tech_top_production;
    qty = (uint16_t)(9u + random0_to_4 - diff) * (1u + world_size);
    if(good == ST_GOOD_CRYSTALS || good == ST_GOOD_ROBOTS)
        qty = qty * (5u - difficulty) / (6u - difficulty) + 1u;
    if(g->cheap_resource >= 0 && w.resource == g->cheap_resource)
        qty += qty / 3u; /* floor(4*qty/3) exactly */
    if(g->expensive_resource >= 0 && w.resource == g->expensive_resource)
        qty = (qty * 3u) >> 2;
    if(g->double_price_status >= 0 && w.status == g->double_price_status)
        qty /= 5u;
    result = (int16_t)qty - random1_to_9 + random2_to_9;
    return result<0 ? 0 : result;
#endif
}
