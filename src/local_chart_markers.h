/* Local chart marker ownership. GPL-2.0-or-later. */
#ifndef ST_LOCAL_CHART_MARKERS_H
#define ST_LOCAL_CHART_MARKERS_H
#include "game.h"
#define ST_LOCAL_WIDTH 144
#define ST_LOCAL_HEIGHT 104
#define ST_LOCAL_X 8
#define ST_LOCAL_Y 16
#define ST_LOCAL_CURSOR 0u
typedef struct {uint8_t x,y,kind,world;} STLocalPoint;
/* Foreground local-map entry; no persistent state or save changes. */
void st_local_markers_draw(const STGame *g,const STLocalPoint *points,uint8_t n) ST_GAME_BANKED;
#endif
