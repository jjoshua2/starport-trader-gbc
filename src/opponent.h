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
#ifdef ST_ACHIEVEMENT_REVIEW
    uint8_t scenario;
#endif
    uint32_t player_worth;
    int16_t police_record;
    uint8_t wild_aboard;
    /* Roster indices 0 = commander, 1..29 = mercenaries, 30 = Zeethibal.
     * NULL roster is supported by standalone formula tests. */
    const uint8_t (*mercenary_skills)[2];
    uint8_t commander_skills[2],zeethibal_skills[2],jarek_bonus,wild_at_kravat;
} STOpponentParams;

typedef struct {
    STEncounterShip ship;
    int8_t gadget[ST_SLOTS];
    uint16_t cargo[ST_GOODS];
    uint8_t kind, fuel, crew_count, trader;
} STOpponent;

enum { ST_OPP_ROLL_SHIP, ST_OPP_ROLL_WEAPON, ST_OPP_ROLL_SHIELD, ST_OPP_ROLL_GADGET };
/* One 0..99 draw: Palm-inclusive ship boundaries; corrected gear weights. */
uint8_t st_enc_catalog_roll(uint8_t category,uint8_t die) ST_OPP_BANKED;

/* Number of candidate ship rolls, including police escalation and difficulty. */
uint16_t st_enc_ship_trials(const STOpponentParams *input) ST_OPP_BANKED;

/* Returns 0 for invalid parameters/impossible ship selection, 1 on success.
 * This ports ordinary pirates, traders and police, not special named captains,
 * space monster or quest/event overrides. When supplied, named roster
 * skills contribute to the generated ordinary/Mantis opponents.
 * Some RNG-dependent details are PALM-original rules, with a deterministic
 * callback substituted for SysRandom().
 */
uint8_t st_enc_generate_opponent(STOpponent *out, const STOpponentParams *input,
                                 STEncounterRoll roll, void *rng) ST_OPP_BANKED;
/* EnemyShipPrice followed by original GetBounty. Gear/pilot/fighter/engineer
 * use effective opponent crew skills and gadgets. */
uint16_t st_enc_opponent_bounty(const STOpponent *out) ST_OPP_BANKED;
#endif
