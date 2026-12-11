#ifndef ST_MARKET_PROFIT_UI_H
#define ST_MARKET_PROFIT_UI_H
#include "game.h"
void st_draw_market_profit(const STGame *g,uint8_t selected,uint8_t resident) ST_GAME_BANKED;
void st_move_market_profit(const STGame *g,uint8_t old,uint8_t selected) ST_GAME_BANKED;
#ifdef ST_MARKET_TERMINAL_PREVIEW
void st_draw_market_terminal(const STGame *g,uint8_t selected,uint8_t selling,uint8_t resident) ST_GAME_BANKED;
void st_move_market_terminal(const STGame *g,uint8_t old,uint8_t selected,uint8_t selling) ST_GAME_BANKED;
#endif
#endif
