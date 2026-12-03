/* Opt-in idle preparation; only cache memory is modified. */
#ifndef ST_LOCAL_CHART_PREPARE_H
#define ST_LOCAL_CHART_PREPARE_H
#include "local_chart_cache.h"
#if defined(ST_LOCAL_CACHE_ENABLED) && defined(ST_LOCAL_PRECACHE_PREVIEW)
void st_local_precache_reset(void) ST_GAME_BANKED;
void st_local_precache_validate(const STGame *g,uint8_t tracked) ST_GAME_BANKED;
void st_local_precache_tick(const STGame *g,uint8_t tracked,uint8_t arriving) ST_GAME_BANKED;
#if defined(ST_LOCAL_CONTEXT_CACHE_ENABLED) && defined(ST_LOCAL_PARTIAL_PREVIEW)
#define ST_LOCAL_PARTIAL_ENABLED
#include "local_chart_raster.h"
/* Consume a compatible completed geometry plan, returning completed
 * raster rows + 1 (0 means use the ordinary cold renderer). */
uint8_t st_local_precache_take_plan(uint8_t *key,STLocalPoint *points,uint8_t *n,
    STLocalPoint *arrow,uint8_t *arrows,STLocalLabel *labels,uint8_t *count,
    uint8_t *ring) ST_GAME_BANKED;
#endif
#endif
#endif
