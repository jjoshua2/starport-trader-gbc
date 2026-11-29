/* Original very-rare contact and Marmoset tonic rules. GPL-2.0-or-later. */
#ifndef ST_RARE_ENCOUNTERS_H
#define ST_RARE_ENCOUNTERS_H
#include "game.h"
#define ST_RARE_OLD 16u
#define ST_RARE_GOOD 32u
#define ST_RARE_BOTTLE_SHIP 14u
uint8_t st_rare_is_bottle(uint8_t kind) ST_GAME_BANKED;
uint8_t st_rare_roll(STGame *g) ST_GAME_BANKED;
void st_rare_bottle_start(STGame *g,uint8_t kind) ST_GAME_BANKED;
uint8_t st_rare_bottle_drink(STGame *g) ST_GAME_BANKED;
uint8_t st_rare_valid(const STGame *g) ST_GAME_BANKED;
#endif
