/* Pure Space Trader 1.2.2 encounter/combat formulas.
 * Copyright (C) 2000-2005 Pieter Spronck (original algorithms).
 * Adaptation Copyright (C) 2026 Starport Trader contributors.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * This library is independent of Palm UI and the evolving shipyard branch.
 * It is not yet wired into the game loop.
 */
#ifndef STARPORT_ENCOUNTER_RULES_H
#define STARPORT_ENCOUNTER_RULES_H
#include <stdint.h>
/* Banked LR35902 combat routines; empty annotation on native host tests. */
#ifdef __SDCC
#define ST_ENC_BANKED __banked
#else
#define ST_ENC_BANKED
#endif
#define ST_ENC_SLOTS 3
#define ST_ENC_MAX_WEAPONS 4
#define ST_ENC_SCARAB_TYPE 13
#define ST_ENC_BEGINNER 0
#define ST_ENC_NORMAL 2
#define ST_ENC_IMPOSSIBLE 4
enum {
    ST_ENC_NONE=0, ST_ENC_PIRATE=1, ST_ENC_POLICE=2, ST_ENC_TRADER=3, ST_ENC_MANTIS=4, ST_ENC_MONSTER=5, ST_ENC_DRAGONFLY=6, ST_ENC_SCARAB=7,
    ST_ENC_MARIE=8, ST_ENC_AHAB=9, ST_ENC_CONRAD=10, ST_ENC_HUIE=11,
    ST_ENC_BOTTLE_OLD=12, ST_ENC_BOTTLE_GOOD=13, ST_ENC_CUSTOMS=14
};
typedef uint16_t (*STEncounterRoll)(void *state,uint16_t max_exclusive);
typedef struct {
    uint8_t ship_type,ship_size,fighter,pilot,engineer;
    uint16_t max_hull,hull;
    int8_t weapon[ST_ENC_SLOTS];
    int8_t shield[ST_ENC_SLOTS];
    uint16_t shield_strength[ST_ENC_SLOTS];
} STEncounterShip;
typedef struct {
    uint8_t difficulty,defender_fleeing,defender_is_player;
    uint8_t player_reactor_active,player_scarab_upgrade;
} STAttackRules;
typedef struct {
    uint8_t hit,destroyed;
    uint16_t shield_damage,hull_damage;
} STAttackResult;
uint16_t st_enc_total_weapons(const int8_t ids[ST_ENC_SLOTS],int8_t min_id,int8_t max_id) ST_ENC_BANKED;
uint8_t st_enc_roll_kind(uint8_t die,uint8_t difficulty,uint8_t is_flea,uint8_t raided,
                         uint8_t pirate_strength,uint8_t police_strength,uint8_t trader_strength,
                         int16_t police_record) ST_ENC_BANKED;
STAttackResult st_enc_attack(const STEncounterShip *attacker, STEncounterShip *defender,
                            STAttackRules rules, STEncounterRoll random_roll,void *rng_state) ST_ENC_BANKED;
uint8_t st_enc_player_escapes(uint8_t difficulty,uint8_t player_pilot,uint8_t opponent_pilot,
                             uint16_t die7,uint16_t die_opponent) ST_ENC_BANKED;
uint8_t st_enc_opponent_escapes(uint8_t player_pilot,uint8_t opponent_pilot,
                               uint16_t die_player,uint16_t die_opponent) ST_ENC_BANKED;
uint16_t st_enc_bounty(uint32_t adjusted_enemy_ship_value) ST_ENC_BANKED;
/* Original Palm Scoop: one biased commodity roll, or no canister. */
#define ST_ENC_NO_SCOOP 255u
uint8_t st_enc_scoop_good(uint8_t difficulty,STEncounterRoll roll,void *state) ST_ENC_BANKED;
#endif
