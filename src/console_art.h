/* Original native console ornaments. GPL-2.0-or-later. */
#ifndef ST_CONSOLE_ART_H
#define ST_CONSOLE_ART_H
#include "game.h"
/* Centered structural headings only. BG0 128..153 on the full ROM. */
enum {
    ST_HEAD_PICK, ST_HEAD_CUSTOM, ST_HEAD_REPLACE, ST_HEAD_SLOTS, ST_HEAD_RANK,
    ST_HEAD_CAREER, ST_HEAD_RETIRE, ST_HEAD_STATS, ST_HEAD_SHIP, ST_HEAD_TRADE,
    ST_HEAD_SERVICE, ST_HEAD_ROSTER, ST_HEAD_COMBAT, ST_HEAD_PRICES,
    ST_HEAD_TRACK, ST_HEAD_SETUP, ST_HEAD_CONTACT,
    ST_HEAD_SETTINGS, ST_HEAD_CONTROLS, ST_HEAD_CREDITS, ST_HEAD_COMPLETE,
    ST_HEAD_DESTROYED, ST_HEAD_MENU, ST_HEAD_COUNT
};
void st_console_heading(uint8_t row,uint8_t heading) ST_GAME_BANKED;
/* Only on cleared console pages. BG0 97..108, existing palette. */
void st_console_result_rule(void) ST_GAME_BANKED;
void st_console_rule(uint8_t row,uint8_t palette) ST_GAME_BANKED;
/* Title-family pages only. BG1 0..79, palettes 3, 4, 6. */
void st_registry_vista(uint8_t row) ST_GAME_BANKED;
void st_draw_replacement(uint8_t slot) ST_GAME_BANKED;
#endif
