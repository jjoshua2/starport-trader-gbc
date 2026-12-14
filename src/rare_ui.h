#ifndef ST_RARE_UI_H
#define ST_RARE_UI_H
#include "game.h"
void st_draw_encounter_confirmation(const STGame *g,uint8_t action) ST_GAME_BANKED;
void st_draw_rare_contact(const STGame *g,uint8_t action) ST_GAME_BANKED;
uint8_t st_encounter_action_control(const STGame *g,uint8_t action) ST_GAME_BANKED;
#endif
