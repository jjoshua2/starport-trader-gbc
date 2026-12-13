/* Review-build controller helpers; the shipping controller retains its layout. */
#ifndef ST_ACHIEVEMENT_CONTROLLER_H
#define ST_ACHIEVEMENT_CONTROLLER_H
#include "game.h"
uint8_t st_ach_review_quantity(const STGame *g,uint8_t good,uint8_t enc_good,uint8_t dumping,uint8_t tab_sell) ST_GAME_BANKED;
uint16_t st_ach_review_price(const STGame *g,uint8_t good,uint8_t enc_good,uint8_t dumping,uint8_t tab_sell) ST_GAME_BANKED;
uint8_t st_ach_review_route(const STGame *g,uint8_t jump_mode,uint8_t to) ST_GAME_BANKED;
uint8_t st_ach_review_target(const STGame *g,uint8_t jump_mode,uint8_t target,uint8_t direction) ST_GAME_BANKED;
#endif
