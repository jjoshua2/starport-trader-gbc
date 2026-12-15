/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_YARD_PREVIEW_H
#define ST_YARD_PREVIEW_H
#include "game.h"
enum { ST_YARD_GAIN=1, ST_YARD_LOSS, ST_YARD_SHIP, ST_RESTORE, ST_BURN, ST_HOLD_IN, ST_HOLD_OUT };
void st_yard_load_meter(void) ST_GAME_BANKED;
void st_yard_ship_panel(const STGame *g,uint8_t hull,uint8_t keep,uint8_t page,uint8_t mode) ST_GAME_BANKED;
void st_yard_kept_capacity(const STGame *g,uint8_t hull,uint8_t keep) ST_GAME_BANKED;
/* ST_SLOTS means add to an empty slot. Otherwise remove the given fitted slot. */
void st_yard_gear_panel(const STGame *g,uint8_t cat,uint8_t item,uint8_t slot,uint8_t status) ST_GAME_BANKED;
#endif
