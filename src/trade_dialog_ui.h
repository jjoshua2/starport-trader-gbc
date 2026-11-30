#ifndef ST_TRADE_DIALOG_UI_H
#define ST_TRADE_DIALOG_UI_H
#include "game.h"
void st_draw_trade_values(const STGame *g,uint8_t selected,uint8_t selling,uint8_t quantity,uint8_t limit,uint8_t clear,uint16_t price) ST_GAME_BANKED;
void st_draw_trade_dialog(const STGame *g,uint8_t selected,uint8_t dumping,uint8_t tab_sell,uint8_t quantity,uint8_t maxq,uint16_t price) ST_GAME_BANKED;
#endif
