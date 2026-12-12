/* Original Space Trader 1.2.2 rare encounters. GPL-2.0-or-later. */
#ifndef ST_RARE_ENCOUNTERS_H
#define ST_RARE_ENCOUNTERS_H
#include "game.h"
#define ST_RARE_CONTINUE 255u
#define ST_RARE_ALL 63u
#define ST_RARE_OLD_SEEN 16u
uint8_t st_rare_training_gain(const STGame *g,uint8_t kind) ST_GAME_BANKED;
uint8_t st_rare_valid(const STGame *g) ST_GAME_BANKED;
uint8_t st_rare_pick(STGame *g) ST_GAME_BANKED;
uint8_t st_rare_eligible(const STGame *g,uint8_t kind) ST_GAME_BANKED;
uint8_t st_rare_start(STGame *g,const STEncounterShip *player,const STOpponentParams *params,
                      uint8_t kind,STEncounterRoll roll) ST_GAME_BANKED;
uint8_t st_rare_options(const STGame *g,uint8_t actions[4]) ST_GAME_BANKED;
uint8_t st_rare_action(STGame *g,uint8_t action) ST_GAME_BANKED;
void st_rare_victory(STGame *g) ST_GAME_BANKED;
#endif
