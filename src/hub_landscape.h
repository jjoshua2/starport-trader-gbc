/* GPL-2.0-or-later. */
#ifndef ST_HUB_LANDSCAPE_H
#define ST_HUB_LANDSCAPE_H
#include <stdint.h>
/* Keep the new T0 scene opt-in until visual and native timing review. */
#ifdef ST_FRONTIER_PREVIEW
#define ST_HUB_FULL_SCENE(tech) ((tech)==7u || (tech)==0u)
void st_draw_frontier_landscape(uint8_t accent) __banked;
void st_restore_frontier_landscape(void) __banked;
void st_frontier_sign_focus(uint8_t item,uint8_t selected) __banked;
#else
#define ST_HUB_FULL_SCENE(tech) ((tech)==7u)
#endif
void st_draw_hub_landscape(uint8_t tech,uint8_t politics) __banked;
/* Only call on a direct same-port return from the text-only report. */
void st_restore_terminal_landscape(void) __banked;
void st_terminal_sign_focus(uint8_t item,uint8_t selected) __banked;
#endif
