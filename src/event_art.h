/* Original event art. GPL-2.0-or-later. */
#ifndef ST_EVENT_ART_H
#define ST_EVENT_ART_H
#include <stdint.h>
/* Returns 1 for a complete precomposed immersive scene. All other events
 * retain their existing dynamic dialogue renderer. */
uint8_t st_draw_event_art(uint8_t event,uint8_t feedback) __banked;
#ifdef ST_WIDE_MOON_OFFER
void st_draw_moon_offer_art(void) __banked;
#endif
#define ST_QUEST_SCENE(event,draw) void draw(void) __banked;
#include "quest_scene_routes.h"
#undef ST_QUEST_SCENE
#endif
