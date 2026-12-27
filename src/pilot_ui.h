/* Player cartridge navigation. Transient UI only. GPL-2.0-or-later */
#ifndef ST_PILOT_UI_H
#define ST_PILOT_UI_H
#include "main_screen.h"

extern uint8_t st_first_flight,st_offer_return,st_market_from_route;
void st_begin_commander(void) ST_MAIN_BANKED;
void st_finish_intro(void) ST_MAIN_BANKED;
uint8_t st_select_captain(void) ST_MAIN_BANKED;
uint8_t st_arrival_page(void) ST_MAIN_BANKED;
uint8_t st_price_shortcut(uint8_t key) ST_MAIN_BANKED;

#endif
