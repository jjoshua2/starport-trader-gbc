#ifndef ST_ENCOUNTER_UI_H
#define ST_ENCOUNTER_UI_H
#include "game.h"
void st_draw_encounter(STGame *g,uint8_t feedback,uint8_t *choice,uint8_t *good,
    uint16_t *drawn_round,uint8_t confirm) ST_GAME_BANKED;
void st_draw_encounter_notice(uint8_t feedback,uint8_t row) ST_GAME_BANKED;
/* Partial redraw of the live combat result. */
void st_draw_auto_hud(const STGame *g) ST_GAME_BANKED;
#endif
