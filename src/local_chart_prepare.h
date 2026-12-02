/* Opt-in idle preparation; only cache memory is modified. */
#ifndef ST_LOCAL_CHART_PREPARE_H
#define ST_LOCAL_CHART_PREPARE_H
#include "local_chart_cache.h"
#if defined(ST_LOCAL_CACHE_ENABLED) && defined(ST_LOCAL_PRECACHE_PREVIEW)
void st_local_precache_reset(void) ST_GAME_BANKED;
void st_local_precache_validate(const STGame *g,uint8_t tracked) ST_GAME_BANKED;
void st_local_precache_tick(const STGame *g,uint8_t tracked,uint8_t arriving) ST_GAME_BANKED;
#endif
#endif
