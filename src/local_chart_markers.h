/* Local chart marker ownership. GPL-2.0-or-later. */
#ifndef ST_LOCAL_CHART_MARKERS_H
#define ST_LOCAL_CHART_MARKERS_H
#include "game.h"
#define ST_LOCAL_WIDTH 144
#define ST_LOCAL_HEIGHT 104
#define ST_LOCAL_X 8
#define ST_LOCAL_Y 16
#define ST_LOCAL_CURSOR 0u
#define ST_LOCAL_CURSOR_TILE 255u
#define ST_LOCAL_QUEST_CURSOR_TILE 254u
#define ST_LOCAL_TECH_DIGITS 217u
/* Install key palettes and the matching row-1 attributes, using the
 * same low/high colors as the planet markers. */
void st_local_tech_key(void) ST_GAME_BANKED;
typedef struct {uint8_t x,y,kind,world;} STLocalPoint;
/* Foreground local-map entry; no persistent state or save changes. */
void st_local_markers_draw(const STGame *g,const STLocalPoint *points,uint8_t n) ST_GAME_BANKED;
/* Call only on a complete local raster cache key hit. */
void st_local_markers_restore(void) ST_GAME_BANKED;
#if defined(ST_LOCAL_PRECACHE_PREVIEW)
/* lines is the eight scanline counters beginning at p->y-4. */
uint8_t st_local_marker_record(const STGame *g,const STLocalPoint *p,uint8_t pass,uint8_t *lines,uint8_t *record) ST_GAME_BANKED;
#endif
#endif
