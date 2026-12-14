/* Space Trader 1.2.2 economic rule extraction — GPL-2.0-or-later.
 * Original game and tables Copyright (C) 2000-2005 Pieter Spronck.
 * Adapted for Starport Trader (2026). Only labels of goods 5 and 8 changed.
 */
#ifndef ST_ORIGINAL_MARKET_H
#define ST_ORIGINAL_MARKET_H
#include <stdint.h>
#define ST_GOODS 10
#define ST_POLITICS 17
#define ST_TECH_LEVELS 8
#define ST_DIFFICULTIES 5
#define ST_GOOD_WATER 0
#define ST_GOOD_FURS 1
#define ST_GOOD_FOOD 2
#define ST_GOOD_ORE 3
#define ST_GOOD_GAMES 4
#define ST_GOOD_BLASTERS 5
#define ST_GOOD_MEDICINE 6
#define ST_GOOD_MACHINES 7
#define ST_GOOD_CRYSTALS 8
#define ST_GOOD_ROBOTS 9
#define ST_STATUS_WAR 1
#define ST_STATUS_DROUGHT 3
#define ST_STATUS_CROP_FAILURE 6
#define ST_STATUS_UNEVENTFUL 0

typedef struct {
    const char *name;
    uint8_t tech_production, tech_usage, tech_top_production;
    int16_t low_tech_price, price_inc, variance;
    int8_t double_price_status, cheap_resource, expensive_resource;
    int16_t orbit_min, orbit_max, orbit_round;
} STGood;
typedef struct {
    const char *name;
    uint8_t reaction_illegal, police, pirates, traders;
    uint8_t min_tech, max_tech, bribe;
    uint8_t crystals_ok, blasters_ok;
    int8_t wanted_good;
} STPolitics;
typedef struct {
    uint8_t tech, politics, status, resource, size;
} STWorldMarket;

extern const STGood st_goods[ST_GOODS];
extern const STPolitics st_politics[ST_POLITICS];
int32_t st_standard_price(uint8_t good, STWorldMarket w);
int32_t st_price_from_standard(uint8_t good,uint8_t status,int32_t standard_price,
                              uint16_t first_roll,uint16_t second_roll);
int32_t st_price_after_event(uint8_t good, STWorldMarket w,
                             uint16_t first_roll, uint16_t second_roll);
#if defined(__SDCC) && defined(ST_ACHIEVEMENT_REVIEW) && defined(ST_PORT_PRICE_LOCAL)
static inline int32_t st_sell_price(int32_t price, uint8_t criminal_below_dubious) {
    if(price <= 0) return 0;
    return criminal_below_dubious ? price * 90 / 100 : price;
}
#else
int32_t st_sell_price(int32_t raw_price, uint8_t criminal_below_dubious);
#endif
#ifndef ST_STOCK_KERNEL_REFERENCE
/* Preconditions: valid market/difficulty/roll and legal commodity. */
uint8_t st_stock_for_allowed(const STGood *good,const STWorldMarket *world,
                             uint8_t difficulty,uint8_t size,uint8_t roll,
                             int8_t drift,uint8_t rare);
#endif
int16_t st_initial_stock(uint8_t good, STWorldMarket w, uint8_t difficulty,
                         uint8_t world_size,
                         uint8_t random0_to_4, uint8_t random1_to_9,
                         uint8_t random2_to_9);
#endif
