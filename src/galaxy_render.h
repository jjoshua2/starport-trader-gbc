#ifndef STARPORT_GALAXY_RENDER_H
#define STARPORT_GALAXY_RENDER_H
#include "game.h"
#if defined(__SDCC)
#define ST_RENDER_BANKED __banked
#else
#define ST_RENDER_BANKED
#endif
#if defined(ST_MAP_VISIT_PREVIEW) && !defined(ST_MAP_CACHE_REFERENCE) && !defined(ST_MAP_RAW_REFERENCE)
#define ST_MAP_VISIT_CACHE
void st_map_visit_reset(void) ST_RENDER_BANKED;
#endif
void st_map_view_reset(void) ST_RENDER_BANKED;
uint8_t st_map_view_next(uint8_t jump,uint8_t jump_ready) ST_RENDER_BANKED;
#ifdef ST_ACHIEVEMENT_REVIEW
uint8_t st_map_side_target(const STGame *g,uint8_t selected,uint8_t forward,uint8_t local) ST_RENDER_BANKED;
#endif
void st_draw_galaxy_map(const STGame *game,uint8_t destination) ST_RENDER_BANKED;
void st_draw_galaxy_map_mode(const STGame *game,uint8_t destination,uint8_t jump,uint8_t tracked) ST_RENDER_BANKED;
/* Only for target-only changes while a full Navigator remains displayed. */
void st_move_galaxy_target(const STGame *game,uint8_t destination,uint8_t jump,uint8_t tracked) ST_RENDER_BANKED;
void st_draw_warp_confirm(const STGame *game,uint8_t destination,uint8_t jump,uint8_t error) ST_RENDER_BANKED;
void st_draw_average_prices(const STGame *game,uint8_t target,uint8_t difference) ST_RENDER_BANKED;
/* Only for a mode toggle on the currently displayed average-price page. */
void st_update_average_prices(const STGame *game,uint8_t difference) ST_RENDER_BANKED;
#endif
