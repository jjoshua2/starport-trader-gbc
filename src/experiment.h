/* Original Space Trader 1.2.2 experiment and portable singularity. GPL-2.0-or-later. */
#ifndef ST_EXPERIMENT_H
#define ST_EXPERIMENT_H
#include "game.h"
#define ST_EX_DALED 17u
#define ST_EX_FAILED 12u
#define ST_EX_READY 13u
#define ST_EX_USED 14u
#define ST_EX_ACKNOWLEDGED 15u
#define ST_EX_RIP_INITIAL 25u
#define ST_EX_NEWS_FAILURE 1u
#define ST_EX_NEWS_RIP 2u
#define ST_EX_NEWS_JUMP 4u
void st_experiment_init(STGame *g) ST_GAME_BANKED;
uint8_t st_experiment_valid(const STGame *g) ST_GAME_BANKED;
uint8_t st_experiment_open(const STGame *g) ST_GAME_BANKED;
uint8_t st_experiment_event(const STGame *g) ST_GAME_BANKED;
uint8_t st_experiment_accept(STGame *g,uint8_t event) ST_GAME_BANKED;
void st_experiment_advance(STGame *g,uint16_t days) ST_GAME_BANKED;
uint8_t st_experiment_redirect(STGame *g,uint8_t dest) ST_GAME_BANKED;
#endif
