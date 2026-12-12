/* Per-player totals inside the existing career extension. GPL-2.0-or-later */
#ifndef ST_LIFETIME_H
#define ST_LIFETIME_H
#include "game.h"
#define ST_LIFETIME_START 3u
#define ST_LIFETIME_BYTES 10u
#define ST_VOYAGES 3u
#define ST_SHIPS_BOUGHT 7u
#define ST_MARGIN 9u
#define ST_RESULT_RECORD 13u
enum { ST_RECORD_NONE, ST_RECORD_FIRST, ST_RECORD_BEST, ST_RECORD_TIE };
void st_lifetime_increment(STGame *g,uint8_t field) ST_GAME_BANKED;
uint32_t st_lifetime_read(const STGame *g,uint8_t field) ST_GAME_BANKED;
void st_lifetime_sale(STGame *g,uint32_t received,uint32_t cost) ST_GAME_BANKED;
#endif
