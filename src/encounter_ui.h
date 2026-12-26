#ifndef ST_ENCOUNTER_UI_H
#define ST_ENCOUNTER_UI_H
#include "game.h"
void st_draw_encounter(STGame *g,uint8_t feedback,uint8_t *choice,uint8_t *good,
    uint16_t *drawn_round,uint8_t confirm,uint8_t last_action,uint8_t auto_action) ST_GAME_BANKED;
void st_draw_encounter_menu(STGame *g,uint8_t feedback,uint8_t *choice,uint8_t *good,
    uint8_t confirm,uint8_t partial) ST_GAME_BANKED;
/* Width of the actual landed message in tiles, or zero for no message. */
uint8_t st_draw_encounter_notice(uint8_t feedback,uint8_t row) ST_GAME_BANKED;
/* Publish only an accepted continuing manual round over its resident art. */
uint8_t st_draw_manual_round(STGame *g,uint8_t feedback,uint8_t *choice,uint8_t *good,
    uint16_t *drawn_round,uint8_t last_action) ST_GAME_BANKED;
/* Synchronous manual action and its revealed, UI-only reward receipt. */
uint8_t st_ui_encounter_action(STGame *g,uint8_t action) ST_GAME_BANKED;
/* UI-only transaction. STGame is private while the next turn is pending;
 * do not read it for a visible UI or autosave until poll returns STOP/REVEAL. */
enum { ST_AUTO_WAIT,ST_AUTO_STOP,ST_AUTO_REVEAL };
void st_auto_begin(const STGame *g) ST_GAME_BANKED;
void st_auto_note_before(const STGame *g) ST_GAME_BANKED;
uint8_t st_auto_after_round(const STGame *g,uint8_t action,uint8_t one_round) ST_GAME_BANKED;
void st_draw_auto_controls(const STGame *g,uint8_t action) ST_GAME_BANKED;
enum { ST_COMBAT_OPTIONS_REDRAW,ST_COMBAT_OPTIONS_BACK,ST_COMBAT_OPTIONS_CHANGED,
       ST_COMBAT_OPTIONS_GUIDE,ST_COMBAT_OPTIONS_RENDERED };
void st_combat_options_begin(void) ST_GAME_BANKED;
void st_draw_combat_options(const STGame *g) ST_GAME_BANKED;
uint8_t st_combat_options_key(STGame *g,uint8_t key) ST_GAME_BANKED;
uint8_t st_auto_poll(STGame *g,uint8_t act,uint8_t keys,uint8_t hit,
                     uint8_t *feedback) ST_GAME_BANKED;
#endif
