/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef STARPORT_CAMPAIGN_RULES_H
#define STARPORT_CAMPAIGN_RULES_H

#include "game.h"

void st_campaign_init(STGame *game) ST_GAME_BANKED;
/* Populate the added routes while retaining the v8 sites and phases. */
void st_campaign_init_expansion(STGame *game) ST_GAME_BANKED;
uint8_t st_campaign_valid(const STGame *game) ST_GAME_BANKED;

/* ST_SYSTEMS means that the contract has no next destination. */
uint8_t st_campaign_world(const STGame *game, uint8_t contract) ST_GAME_BANKED;
uint16_t st_campaign_cash_reward(uint8_t contract) ST_GAME_BANKED;

/* Accept an offer, complete the next local objective, or claim a reward. */
uint8_t st_campaign_advance(STGame *game, uint8_t contract) ST_GAME_BANKED;
/* Advance an active rescue deadline only after a committed warp. */
void st_campaign_tick(STGame *game) ST_GAME_BANKED;

/* Orbital calls are available at the site of an accepted rescue or bounty. */
uint8_t st_campaign_orbital_contact(const STGame *game) ST_GAME_BANKED;
/* Called by encounter rules before clearing a completed contact. */
void st_campaign_resolve_contact(STGame *game, uint8_t kind) ST_GAME_BANKED;

#endif
