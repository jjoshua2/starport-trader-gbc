/* Fixed-bank wrapper for original opponent-generation code located in
 * the default ROM area. Needed by bank-3 combat session functions.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef STARPORT_ENCOUNTER_BRIDGE_H
#define STARPORT_ENCOUNTER_BRIDGE_H
#include "opponent.h"
#if defined(__SDCC)
#define ST_BRIDGE_HOME __nonbanked
#else
#define ST_BRIDGE_HOME
#endif
uint8_t st_enc_generate_opponent_cross(STOpponent *out,const STOpponentParams *p,
    STEncounterRoll roll,void *state) ST_BRIDGE_HOME;
uint16_t st_enc_opponent_bounty_cross(const STOpponent *p) ST_BRIDGE_HOME;
#endif
