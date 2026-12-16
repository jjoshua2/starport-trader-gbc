/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_MENU_MOTION_H
#define ST_MENU_MOTION_H
#include "game.h"
void st_menu_motion_begin(void) ST_GAME_BANKED;
void st_menu_motion_tick(uint8_t keys) ST_GAME_BANKED;
void st_delivery_mark(uint8_t event) ST_GAME_BANKED;
void st_record_mark(uint8_t result) ST_GAME_BANKED;
extern uint8_t st_fresh_result;
/* Only the route renderer publishes cells. Other map views clear the goal. */
extern uint8_t st_route_origin,st_route_goal;
#endif
