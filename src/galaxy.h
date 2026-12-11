/* Space Trader 1.2.2 procedural galaxy extraction, GPL-2.0-or-later.
 * Original algorithms and system names: Pieter Spronck (C) 2000-2005.
 * Palm SysRandom is replaced by an explicit reproducible seed stream.
 */
#ifndef STARPORT_GALAXY_H
#define STARPORT_GALAXY_H
#include <stdint.h>
#include "original_market.h"
#define ST_SYSTEMS 120
#define ST_WORMHOLES 6
#define ST_GALAXY_WIDTH 150
#define ST_GALAXY_HEIGHT 110
#define ST_MIN_DIST 6
#define ST_CLOSE_DIST 13
#define ST_GNAT_FUEL_TANK 14
#define ST_GNAT_CARGO_BAYS 15
#define ST_GNAT_FUEL_PRICE 2
#define ST_WORMHOLE_TAX (25u * ST_GNAT_FUEL_PRICE)
typedef struct {
    STWorldMarket market;
    uint8_t x,y,countdown;
    uint16_t stock[ST_GOODS];
} STSystem;
typedef struct {
    STSystem systems[ST_SYSTEMS];
    uint8_t wormholes[ST_WORMHOLES];
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    uint8_t scenario; /* immutable engine rules; checked against achievement metadata */
#endif
    uint32_t rng_state; /* serialized nonzero four-lane PRNG state */
} STGalaxy;
extern const char *const st_system_names[ST_SYSTEMS];
#ifdef __SDCC
#define ST_GALAXY_HOME __nonbanked
#define ST_GALAXY_HASH_BANKED __banked
#else
#define ST_GALAXY_HOME
#define ST_GALAXY_HASH_BANKED
#endif
/* Full-map fold retained for host verification and diagnostic reference builds. */
uint32_t st_quest_coordinate_hash(const STGalaxy *galaxy,uint32_t seed,uint8_t first) ST_GALAXY_HASH_BANKED;
/* Stable map fingerprint plus domain salt. Does not read the live RNG. */
uint32_t st_quest_init_seed(const STGalaxy *galaxy,uint32_t salt,uint8_t first) ST_GALAXY_HASH_BANKED;
uint16_t st_random(STGalaxy *galaxy, uint16_t max_exclusive) ST_GALAXY_HOME;
#ifndef ST_RNG_LEGACY
uint8_t st_seed_roll(uint32_t *seed,uint8_t bound) ST_GALAXY_HOME;
#endif
uint16_t st_squared_distance(const STSystem *a, const STSystem *b) ST_GALAXY_HOME;
uint8_t st_travel_distance(const STSystem *a, const STSystem *b);
/* Nearest-distance 70 starts at 69*70+1; ties retain first candidate. */
#define ST_QUEST_MIN_SQUARED 4831u
/* upper=0 initially; then first squared value rounding to the best distance. */
uint8_t st_quest_distance_improves(uint16_t squared,uint16_t *upper);
uint8_t st_within_travel_range(const STSystem *a,const STSystem *b,uint8_t fuel);
uint8_t st_generate_galaxy(STGalaxy *galaxy, uint32_t seed, uint8_t difficulty);
/* Only the experimental achievement cartridge relocates this cold path. */
#if defined(__SDCC) && defined(ST_ACHIEVEMENT_REVIEW)
#define ST_GALAXY_START_BANKED __banked
#else
#define ST_GALAXY_START_BANKED
#endif
uint8_t st_find_start(STGalaxy *galaxy) ST_GALAXY_START_BANKED;
uint8_t st_fixed_quest_world(uint8_t world);
uint8_t st_is_wormhole_route(const STGalaxy *galaxy, uint8_t origin, uint8_t destination) ST_GALAXY_HOME;
void st_advance_worlds(STGalaxy *galaxy, uint8_t difficulty);
uint8_t st_reachable_count(const STGalaxy *galaxy, uint8_t world, uint8_t tank);
#ifndef __SDCC
uint8_t st_test_placement_limits(void);
uint8_t st_test_market_pairs(void);
uint8_t st_test_stock_drift_pairs(void);
#endif
#endif
