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
typedef struct {
    STEncounterSession session;
    uint8_t active,ticks_left,raided,kind;
} STEncounterState;
#endif
