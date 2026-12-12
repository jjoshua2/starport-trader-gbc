/* Controller-independent bridge between 120-system travel and original encounter
 * generation/session rules. GPL-2.0-or-later; original rules (C) Pieter Spronck.
 * Other special/quest encounters remain unimplemented.
 */
#ifndef STARPORT_ENCOUNTER_GAME_H
#define STARPORT_ENCOUNTER_GAME_H
#include "encounter_session.h"
#define ST_ROUTE_ROLLS 20u
#define ST_ENC_OUTCOME_STILL_FIGHTING 0u
#define ST_ENC_OUTCOME_ADVANCED 1u
#define ST_ENC_OUTCOME_ESCAPED 2u
#define ST_ENC_OUTCOME_WON 3u
#define ST_ENC_OUTCOME_DESTROYED 4u
#define ST_ENC_OUTCOME_INVALID 5u
#define ST_ENC_OUTCOME_CLEARED 6u
#define ST_ENC_OUTCOME_SEIZED 7u
#define ST_ENC_OUTCOME_BRIBED 8u
#define ST_ENC_OUTCOME_SURRENDERED 9u
#define ST_ENC_OUTCOME_TRADED 10u
#define ST_ENC_OUTCOME_SALVAGED 11u
#define ST_ENC_OUTCOME_BOARDED 12u
#define ST_ENC_OUTCOME_RESCUED 13u
#define ST_ENC_OUTCOME_ARRESTED 14u
#define ST_ENC_OUTCOME_ARTIFACT_LOST 15u
#define ST_ENC_OUTCOME_JETTISONED 16u
#define ST_ENC_OUTCOME_LITTERING 17u
#define ST_ENC_OUTCOME_TRAINED 18u
#define ST_ENC_OUTCOME_TONIC_GOOD 19u
#define ST_ENC_OUTCOME_TONIC_OLD 20u
#define ST_ENC_OUTCOME_BLACKMAIL 21u
#ifdef ST_ACHIEVEMENT_REVIEW
#define ST_ENC_OUTCOME_REACTOR_ONLY 22u
#endif
#define ST_ENC_ACTION_INSPECT 3u
#define ST_ENC_ACTION_BRIBE 4u
#define ST_ENC_ACTION_SURRENDER 5u
#define ST_ENC_ACTION_BUY 6u
#define ST_ENC_ACTION_SELL 7u
#define ST_ENC_ACTION_SALVAGE 8u
#define ST_ENC_ACTION_BOARD 9u
#define ST_ENC_ACTION_YIELD 10u
#define ST_ENC_ACTION_GIVE_ARTIFACT 11u
#define ST_ENC_ACTION_JETTISON 12u /* UI quantity selection */
#define ST_ENC_ACTION_MEET 13u
#define ST_ENC_ACTION_DRINK 14u
#define ST_ENC_ACTION_LOOT 15u
#define ST_ENC_ACTION_PLUNDER 16u
#define ST_ENC_ACTION_NO_SHORTCUT 255u /* Never dispatched as an action. */
#ifdef __SDCC
#define ST_ENC_GAME_BANKED __banked
#else
#define ST_ENC_GAME_BANKED
#endif
/* Direction uses the player's point of view. The quote roll is 0 through 99. */
uint16_t st_enc_orbit_price(uint8_t action,uint8_t good,uint16_t base,uint8_t roll) ST_ENC_GAME_BANKED;
typedef struct {
    STEncounterSession session;
    uint8_t active,ticks_left,raided,kind,inspected,orbit_offer,arrival_pending; /* Frozen direction for this contact. */
} STEncounterState;
#endif
