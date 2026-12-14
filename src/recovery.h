#ifndef STARPORT_RECOVERY_H
#define STARPORT_RECOVERY_H

#include "game.h"

#define ST_ESCAPE_POD_COST 2000UL

/* Read-only eligibility shared by the coverage display and purchase. */
uint8_t st_recovery_pod_status(const STGame *game) ST_GAME_BANKED;
uint8_t st_recovery_buy_pod(STGame *game) ST_GAME_BANKED;
uint8_t st_recovery_toggle_insurance(STGame *game) ST_GAME_BANKED;
int32_t st_recovery_ship_value(const STGame *game) ST_GAME_BANKED;
uint32_t st_recovery_premium(const STGame *game) ST_GAME_BANKED;
uint8_t st_recovery_on_loss(STGame *game) ST_GAME_BANKED;
/* Arrival at reactor status 20; consume the reactor before recovery. */
uint8_t st_recovery_on_meltdown(STGame *game) ST_GAME_BANKED;

#endif
