/* Native ship showroom, GPL-2.0-or-later. */
#ifndef ST_SHIP_SHOWCASE_H
#define ST_SHIP_SHOWCASE_H
#include "game.h"
void st_showcase_frame(uint8_t hull,uint8_t page,uint8_t pests,uint8_t load_art) ST_GAME_BANKED;
void st_showcase_art_0(uint8_t hull) __banked;
void st_showcase_art_1(uint8_t hull) __banked;
#endif
