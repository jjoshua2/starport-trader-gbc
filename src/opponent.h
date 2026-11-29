/* Original Space Trader 1.2.2 non-special opponent generator.
 * Copyright (C) 2000-2005 Pieter Spronck; adapted GPL-2.0-or-later.
 * Uses injected RNG so it can be tested on a host and compiled for GBC.
 */
#ifndef ST_OPPONENT_H
#define ST_OPPONENT_H
#include "encounter_rules.h"
#include "original_market.h"
#include "ship_catalog.h"
#if defined(__SDCC)
#define ST_OPP_BANKED __banked
#else
#define ST_OPP_BANKED
#endif

typedef struct {
    uint8_t kind, difficulty, politics;
    uint32_t player_worth;
    int16_t police_record;
    uint8_t wild_aboard;
} STOpponentParams;

typedef struct {
    STEncounterShip ship;
    int8_t gadget[ST_SLOTS];
    uint16_t cargo[ST_GOODS];
    uint8_t kind, fuel, crew_count, trader;
} STOpponent;

/* Pure cumulative lottery for ordinary equipment, using the original
 * catalog weights. Invalid category/roll returns 255. */
enum { ST_OPP_WEAPON, ST_OPP_SHIELD, ST_OPP_GADGET };
uint8_t st_enc_gear_for_roll(uint8_t category,uint8_t roll) ST_OPP_BANKED;

/* Number of candidate ship rolls, including police escalation and difficulty. */
uint16_t st_enc_ship_trials(const STOpponentParams *input) ST_OPP_BANKED;

/* Returns 0 for invalid parameters/impossible ship selection, 1 on success.
 * This ports ordinary pirates, traders and police, not special named captains,
 * Mantis, space monster, quest/event overrides, or extra mercenary skills.
 * Some RNG-dependent details are PALM-original rules, with a deterministic
 * callback substituted for SysRandom().
 */
uint8_t st_enc_generate_opponent(STOpponent *out, const STOpponentParams *input,
                                 STEncounterRoll roll, void *rng) ST_OPP_BANKED;
/* EnemyShipPrice followed by original GetBounty. Gear/pilot/fighter/engineer
 * use primary opponent pilot and gadgets; hired crew skill effects TBD. */
uint16_t st_enc_opponent_bounty(const STOpponent *out) ST_OPP_BANKED;
#endif
