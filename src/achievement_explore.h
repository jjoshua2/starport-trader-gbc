/* Read-only exploration view for the achievement build. GPL-2.0-or-later. */
#ifndef ST_ACHIEVEMENT_EXPLORE_H
#define ST_ACHIEVEMENT_EXPLORE_H
#include "map_projection.h"
#define ST_EXPLORE_CELLS (ST_MAP_ROWS*ST_MAP_COLUMNS)
/* Larger values win projection collisions: range first, then unvisited.
 * Home/selected are published last. All counts are exact world counts,
 * never a count of coarse chart cells. */
enum { ST_EXPLORE_EMPTY, ST_EXPLORE_FAR_SEEN, ST_EXPLORE_FAR_NEW,
       ST_EXPLORE_NEAR_SEEN, ST_EXPLORE_NEAR_NEW, ST_EXPLORE_HOME,
       ST_EXPLORE_TARGET, ST_EXPLORE_BOTH };
typedef struct {
    uint8_t cells[ST_EXPLORE_CELLS];
    uint8_t seen, reachable_new, selected_valid, selected_seen;
} STExploreChart;
uint8_t st_explore_cell(const STSystem *world) ST_MAP_BANKED;
void st_explore_chart(const STGame *g,uint8_t target,STExploreChart *out) ST_MAP_BANKED;
uint8_t st_explore_next(const STGame *g,uint8_t previous,uint8_t forward) ST_MAP_BANKED;
void st_draw_explore(const STGame *g,uint8_t selected,uint8_t initial) ST_MAP_BANKED;
#endif
