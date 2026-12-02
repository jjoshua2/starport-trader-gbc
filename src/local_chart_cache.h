/* Temporary, target-independent local chart cache in spare CGB WRAM.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_LOCAL_CHART_CACHE_H
#define ST_LOCAL_CHART_CACHE_H
#include "map_projection.h"
/* Keep all older A/B controls isolated from this experiment. */
#if !defined(ST_LOCAL_CHART_REFERENCE) && !defined(ST_LOCAL_STAMP_REFERENCE) && !defined(ST_LOCAL_RASTER_CACHE_REFERENCE)
#define ST_LOCAL_CACHE_ENABLED
#define ST_LOCAL_CACHE_COLS 18u
#define ST_LOCAL_CACHE_ROWS 13u
#define ST_LOCAL_CACHE_TILE_BYTES (ST_LOCAL_CACHE_COLS*ST_LOCAL_CACHE_ROWS*16u)
#define ST_LOCAL_CACHE_KEY_OFFSET (ST_LOCAL_CACHE_TILE_BYTES+ST_LOCAL_CACHE_COLS*ST_LOCAL_CACHE_ROWS)
#define ST_LOCAL_CACHE_KEY_BYTES (5u+ST_MAP_REACHABLE_BYTES+ST_MAP_QUEST_MAX)
#ifndef ST_LOCAL_MARKER_CACHE_REFERENCE
#define ST_LOCAL_MARKER_CACHE_ENABLED
/* Count plus 39 (world, packed tile/palette) pairs. Only the raster's
 * exact key and uninterrupted-session validity authorize these records. */
#define ST_LOCAL_MARKER_CACHE_OFFSET (ST_LOCAL_CACHE_KEY_OFFSET+ST_LOCAL_CACHE_KEY_BYTES)
#define ST_LOCAL_MARKER_CACHE_BYTES (1u+39u*2u)
#endif
void st_local_cache_reset(void) ST_GAME_BANKED;
uint8_t st_local_cache_match(const uint8_t *key) ST_GAME_BANKED;
void st_local_cache_seal(uint8_t *key) ST_GAME_BANKED;
void st_local_cache_copy(uint8_t *live,uint16_t offset,uint16_t size,uint8_t restore) ST_GAME_BANKED;
#endif
#endif
