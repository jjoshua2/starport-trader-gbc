/* GPL-2.0-or-later. */
#ifndef ST_HUB_LANDSCAPE_H
#define ST_HUB_LANDSCAPE_H
#include <stdint.h>
/* The port scene begins on screen row 3. No sign, hull or traffic
 * uses the fourth row of scenery, even while a receipt is visible. */
#define ST_HUB_NOTICE_ROW 6u
/* Full-size builds enable all eight scenes; compact/legacy diagnostics
 * may deliberately retain the smaller panorama. */
#if defined(ST_ALL_PORTS_PREVIEW) && !defined(ST_FRONTIER_PREVIEW)
#define ST_FRONTIER_PREVIEW
#endif
#ifdef ST_FRONTIER_PREVIEW
#ifdef ST_ALL_PORTS_PREVIEW
#define ST_HUB_FULL_SCENE(tech) ((tech)<8u)
void st_regional_draw(uint8_t tech,uint8_t accent) __banked;
void st_regional_restore(uint8_t tech,uint8_t notice_only) __banked;
void st_regional_focus(uint8_t tech,uint8_t item,uint8_t selected) __banked;
#else
#define ST_HUB_FULL_SCENE(tech) ((tech)==7u || (tech)==0u)
#endif
void st_draw_frontier_landscape(uint8_t accent) __banked;
void st_restore_frontier_landscape(uint8_t notice_only) __banked;
void st_frontier_sign_focus(uint8_t item,uint8_t selected) __banked;
#else
#define ST_HUB_FULL_SCENE(tech) ((tech)==7u)
#endif
void st_draw_hub_landscape(uint8_t tech,uint8_t politics) __banked;
/* Only call when the controller proves same-port scene ownership. */
void st_restore_terminal_landscape(uint8_t notice_only) __banked;
void st_terminal_sign_focus(uint8_t item,uint8_t selected) __banked;
#endif
