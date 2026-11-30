/* Native ship showroom, GPL-2.0-or-later. */
#ifndef ST_SHIP_SHOWCASE_H
#define ST_SHIP_SHOWCASE_H
#include "game.h"
void st_draw_ship_showcase(const STGame *g,uint8_t hull) ST_GAME_BANKED;
void st_showcase_art_0(uint8_t hull) __banked;
void st_showcase_art_1(uint8_t hull) __banked;
void st_showcase_art_2(uint8_t hull) __banked;
void st_showcase_art_3(uint8_t hull) __banked;
#endif
