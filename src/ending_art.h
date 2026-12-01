/* Static screen-local native ending art. GPL-2.0-or-later. */
#ifndef ST_ENDING_ART_H
#define ST_ENDING_ART_H
#include <stdint.h>
enum { ST_ENDING_ART_MOON, ST_ENDING_ART_DEFEAT, ST_ENDING_ART_RETIRE };
void st_draw_ending_art(uint8_t kind) __banked;
#endif
