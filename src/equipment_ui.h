/* Equipment catalog and exact sale preview. GPL-2.0-or-later. */
#ifndef ST_EQUIPMENT_UI_H
#define ST_EQUIPMENT_UI_H
#include "game.h"
void st_draw_equipment_buy(const STGame *g,uint8_t category,uint8_t item,uint8_t confirm,uint8_t feedback,uint8_t partial) ST_GAME_BANKED;
void st_draw_equipment_sell(const STGame *g,uint8_t category,uint8_t slot,uint8_t confirm,uint8_t feedback,uint8_t partial) ST_GAME_BANKED;
#endif
