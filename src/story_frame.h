/* Original native narrative frame, GPL-2.0-or-later. */
#ifndef ST_STORY_FRAME_H
#define ST_STORY_FRAME_H
#include <stdint.h>
/* Caller reserves outer columns on first..last and the whole rail row.
 * Uses current palette 0, bank-1 background patterns 240..244.
 * No new inputs, game state, allocations or waits. */
void st_story_frame(uint8_t first,uint8_t last,uint8_t rail) __banked;
#endif
