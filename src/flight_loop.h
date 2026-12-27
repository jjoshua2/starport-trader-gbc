/* Landed controls for the integrated cartridge. SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_FLIGHT_LOOP_H
#define ST_FLIGHT_LOOP_H
#include "main_screen.h"
enum { LOOP_PASS, LOOP_HANDLED, LOOP_DRAW, LOOP_COMMIT };
void st_loop_reset(void) ST_MAIN_BANKED;
void st_loop_route(void) ST_MAIN_BANKED;
void st_loop_land(void) ST_MAIN_BANKED;
uint8_t st_loop_key(uint8_t key) ST_MAIN_BANKED;
void st_loop_pin(uint8_t event) ST_MAIN_BANKED;
uint8_t st_loop_trade_done(void) ST_MAIN_BANKED;
uint8_t st_loop_launch(void) ST_MAIN_BANKED;
uint8_t st_loop_short_visit(void) ST_MAIN_BANKED;
extern uint8_t st_quick_row,st_quick_choices,st_swap_slot;
uint8_t st_swap_next(uint8_t start,uint8_t forward) ST_MAIN_BANKED;
void st_loop_draw(void) ST_MAIN_BANKED;
#endif
