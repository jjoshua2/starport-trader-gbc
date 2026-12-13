/* Per-player totals in STGame.lifetime. GPL-2.0-or-later */
#ifndef ST_LIFETIME_H
#define ST_LIFETIME_H
#include "game.h"
#define ST_VOYAGES 0u
#define ST_SHIPS_BOUGHT 4u
#define ST_MARGIN 6u
void st_lifetime_increment(STGame *g,uint8_t field) ST_GAME_BANKED;
uint32_t st_lifetime_read(const STGame *g,uint8_t field) ST_GAME_BANKED;
void st_lifetime_sale(STGame *g,uint32_t received,uint32_t cost) ST_GAME_BANKED;
#endif
