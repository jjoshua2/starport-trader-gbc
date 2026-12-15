/* Original Space Trader 1.2.2 named mercenary rules. GPL-2.0-or-later. */
#ifndef ST_MERCENARY_H
#define ST_MERCENARY_H
#include "game.h"
void st_mercenary_init(STGame *g) ST_GAME_BANKED;
uint8_t st_mercenary_valid(const STGame *g) ST_GAME_BANKED;
uint8_t st_mercenary_count(const STGame *g) ST_GAME_BANKED;
uint8_t st_mercenary_offer(const STGame *g) ST_GAME_BANKED;
uint8_t st_mercenary_skill(const STGame *g,uint8_t id,uint8_t skill) ST_GAME_BANKED;
uint8_t st_mercenary_wage(const STGame *g,uint8_t id) ST_GAME_BANKED;
/* Includes passengers, retained contracts and physical roster slots. */
uint8_t st_mercenary_hire_status(const STGame *g,uint8_t id) ST_GAME_BANKED;
/* Read-only resulting ship skill; unavailable hires retain the current value. */
uint8_t st_game_skill_after_hire(const STGame *g,uint8_t id,uint8_t skill) ST_GAME_BANKED;
/* Same slot numbering as st_mercenary_dismiss. Unavailable actions leave skills unchanged. */
uint8_t st_game_skill_after_dismiss(const STGame *g,uint8_t slot,uint8_t skill) ST_GAME_BANKED;
uint8_t st_mercenary_hire(STGame *g,uint8_t id) ST_GAME_BANKED;
uint8_t st_mercenary_dismiss(STGame *g,uint8_t slot) ST_GAME_BANKED;
#endif
