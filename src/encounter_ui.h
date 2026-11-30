#ifndef ST_ENCOUNTER_UI_H
#define ST_ENCOUNTER_UI_H
#include "game.h"
void st_draw_encounter(STGame *g,uint8_t feedback,uint8_t *choice,uint8_t *good,
    uint16_t *drawn_round,uint8_t confirm) ST_GAME_BANKED;
void st_draw_encounter_notice(uint8_t feedback,uint8_t row) ST_GAME_BANKED;
/* Hidden numeric HUD is prepared in WRAM, then copied only at commit. */
void st_prepare_auto_hud(const STGame *g) ST_GAME_BANKED;
void st_publish_auto_hud(void) ST_GAME_BANKED;
#endif
