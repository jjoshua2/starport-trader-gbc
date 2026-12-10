/* Turn-based encounter lifecycle around original Space Trader attack formulas.
 * Pieter Spronck (C) 2000-2005; GPL-2.0-or-later adaptation.
 * Persistent encounter session used by the game bridge and GBC UI.
 */
#ifndef ST_ENCOUNTER_SESSION_H
#define ST_ENCOUNTER_SESSION_H
#include "opponent.h"
#ifdef __SDCC
#define ST_SESSION_BANKED __banked
#else
#define ST_SESSION_BANKED
#endif

#define ST_ENC_ACTION_IGNORE 0u
#define ST_ENC_ACTION_FLEE 1u
#define ST_ENC_ACTION_ATTACK 2u

#define ST_ENC_ACTIVE 0u
#define ST_ENC_IGNORED 1u
#define ST_ENC_ESCAPED 2u
#define ST_ENC_WON 3u
#define ST_ENC_LOST 4u
#define ST_ENC_BOTH_LOST 5u
#define ST_ENC_OPPONENT_ESCAPED 6u
#define ST_ENC_BOARDING 7u /* Plunder dialog, penalty already applied. */

typedef struct {
    STEncounterShip player;
    STOpponent opponent;
    uint8_t phase, difficulty, hostile, opponent_fleeing, provoked, rounds;
    uint8_t police_pass; /* Neutral patrol not requesting an inspection. */
    uint8_t opponent_surrendered; /* Explicit plunder offer, not ordinary flight. */
    int16_t police_record;
    uint16_t reward_credits;
    int16_t reputation_gain;
} STEncounterSession;

typedef struct {
    uint8_t accepted, phase;
    uint16_t player_shield_damage, player_hull_damage;
    uint16_t enemy_shield_damage, enemy_hull_damage;
    uint16_t reward_credits;
} STEncounterTurn;

uint8_t st_enc_session_start(STEncounterSession *session,
                             const STEncounterShip *player,
                             const STOpponentParams *params,
                             STEncounterRoll roll, void *rng) ST_SESSION_BANKED;
/* Palm Traveler.c: choose police posture once when a route contact begins.
 * Return zero only for an undetected, non-hostile patrol. */
uint8_t st_enc_session_patrol(STEncounterSession *session,uint16_t reputation,
    uint8_t player_cloak,uint8_t *inspected,STEncounterRoll roll,void *rng) ST_SESSION_BANKED;
#ifdef ST_ACHIEVEMENT_REVIEW
uint8_t st_enc_session_patrol_rule(STEncounterSession *session,uint16_t reputation,
    uint8_t player_cloak,uint8_t *inspected,STEncounterRoll roll,void *rng,uint8_t scenario) ST_SESSION_BANKED;
#endif
/* Initial pirate/trader reaction (Traveler.c); zero means an unseen contact. */
uint8_t st_enc_session_civilian(STEncounterSession *session,uint16_t reputation,
    uint8_t player_cloak,STEncounterRoll roll,void *rng) ST_SESSION_BANKED;
/* Palm Encounter.c ExecuteAction: damage relative to the start of this
 * round (not the catalog hull) controls retreat and surrender. */
void st_enc_session_react(STEncounterSession *session,uint16_t player_before,
    uint16_t opponent_before,STEncounterRoll roll,void *rng) ST_SESSION_BANKED;
/* Apply source attack-event penalties before a trader changes posture. */
void st_enc_session_note_attack(STEncounterSession *session) ST_SESSION_BANKED;
/* Runtime quest flag keeps the persistent encounter ABI unchanged. */
void st_enc_session_step_reactor(STEncounterSession *session,uint8_t action,
    STEncounterTurn *out,STEncounterRoll roll,void *rng,uint8_t reactor_active) ST_SESSION_BANKED;
void st_enc_session_step(STEncounterSession *session, uint8_t action,
                         STEncounterTurn *out, STEncounterRoll roll, void *rng) ST_SESSION_BANKED;
#endif
