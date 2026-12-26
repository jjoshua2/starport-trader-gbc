/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_POD_UI_H
#define ST_POD_UI_H
#include "main_screen.h"
#define PAGE_POD 59u
enum { ST_POD_IDLE, ST_POD_DRAW, ST_POD_SAVE };
uint8_t st_pod_landing(uint8_t rescue) ST_MAIN_BANKED;
void st_draw_pod(void) ST_MAIN_BANKED;
uint8_t st_pod_poll(uint8_t hit) ST_MAIN_BANKED;
extern uint8_t st_lost_hull;
void st_eject_begin(void) ST_MAIN_BANKED;
void st_eject_tick(uint8_t t) ST_MAIN_BANKED;
#endif
