/* Optional original-style short-range navigation. GPL-2.0-or-later. */
#ifndef ST_LOCAL_CHART_H
#define ST_LOCAL_CHART_H
#include "game.h"
void st_draw_local_chart(const STGame *g,uint8_t selected,uint8_t tracked) ST_GAME_BANKED;
void st_move_local_target(const STGame *g,uint8_t selected) ST_GAME_BANKED;
void st_hide_local_chart(void) ST_GAME_BANKED;
void st_draw_tracking(const STGame *g,uint8_t cursor,uint8_t tracked) ST_GAME_BANKED;
/* Same tracking screen only; objective text and artwork stay resident. */
void st_move_tracking_cursor(uint8_t previous,uint8_t cursor) ST_GAME_BANKED;
/* Return 1 to leave the tracking selector, 0 to stay. */
uint8_t st_tracking_key(const STGame *g,uint8_t key,uint8_t *cursor,uint8_t *tracked) ST_GAME_BANKED;
#endif
