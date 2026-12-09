/* Temporary, target-independent local chart cache in spare CGB WRAM.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_LOCAL_CHART_CACHE_H
#define ST_LOCAL_CHART_CACHE_H
#include "map_projection.h"
/* Keep all older A/B controls isolated from this experiment. */
#if !defined(ST_LOCAL_CHART_REFERENCE) && !defined(ST_LOCAL_STAMP_REFERENCE) && !defined(ST_LOCAL_RASTER_CACHE_REFERENCE)
#define ST_LOCAL_CACHE_ENABLED
#ifdef ST_LOCAL_PACKED_CACHE_PREVIEW
#define ST_LOCAL_PACKED_CACHE
#endif
#define ST_LOCAL_CACHE_COLS 18u
#define ST_LOCAL_CACHE_ROWS 13u
#define ST_LOCAL_CACHE_TILE_BYTES (ST_LOCAL_CACHE_COLS*ST_LOCAL_CACHE_ROWS*16u)
#define ST_LOCAL_CACHE_KEY_OFFSET (ST_LOCAL_CACHE_TILE_BYTES+ST_LOCAL_CACHE_COLS*ST_LOCAL_CACHE_ROWS)
#define ST_LOCAL_CACHE_KEY_BYTES (5u+ST_MAP_REACHABLE_BYTES+ST_MAP_QUEST_MAX)
#ifndef ST_LOCAL_MARKER_CACHE_REFERENCE
#define ST_LOCAL_MARKER_CACHE_ENABLED
/* Bank 6: count plus complete OAM prefix, y/x/tile/attributes.
 * Bank 4 remains unchanged; slot 0 and unused slots are never cached. */
#define ST_LOCAL_MARKER_CACHE_BYTES (1u+39u*4u)
void st_local_marker_copy(uint8_t *live,uint16_t offset,uint16_t size,uint8_t restore) ST_GAME_BANKED;
#endif
void st_local_cache_reset(void) ST_GAME_BANKED;
#ifdef ST_LOCAL_PRECACHE_PREVIEW
uint8_t st_local_cache_ready(void) ST_GAME_BANKED;
#endif
/* Reachability is derived from immutable per-visit geometry, directed
 * wormholes, current world and fuel. A complete admitted-marker hit can
 * reuse the sealed bitset without scanning 120 worlds again. */
#if defined(ST_LOCAL_MARKER_CACHE_ENABLED) && !defined(ST_LOCAL_CONTEXT_REFERENCE)
#define ST_LOCAL_CONTEXT_CACHE_ENABLED
uint8_t st_local_cache_match_context(const uint8_t *key) ST_GAME_BANKED;
#else
uint8_t st_local_cache_match(const uint8_t *key) ST_GAME_BANKED;
#endif
#ifdef ST_LOCAL_PACKED_CACHE
void st_local_cache_seal(uint8_t *key,uint8_t packed_count) ST_GAME_BANKED;
#define ST_LOCAL_SEAL(key,count) st_local_cache_seal(key,count)
#else
void st_local_cache_seal(uint8_t *key) ST_GAME_BANKED;
#define ST_LOCAL_SEAL(key,count) st_local_cache_seal(key)
#endif
void st_local_cache_copy(uint8_t *live,uint16_t offset,uint16_t size,uint8_t restore) ST_GAME_BANKED;
#ifndef ST_LOCAL_CACHE_DMA_REFERENCE
uint8_t st_local_cache_try_dma(void) ST_GAME_BANKED;
#if defined(ST_LOCAL_COLD_DMA) && defined(ST_ALWAYS_DOUBLE_SPEED) && defined(ST_LOCAL_PACKED_CACHE) && defined(ST_LOCAL_MARKER_CACHE_ENABLED) && !defined(ST_LOCAL_PACKET_REFERENCE)
#define ST_LOCAL_COLD_DMA_ENABLED
/* Only the foreground renderer may use this before sealing. All rows
 * and their dense IDs must already be complete; no valid cache or
 * marker record is published by the transfer itself. */
uint8_t st_local_cache_publish_raster(uint8_t count) ST_GAME_BANKED;
#endif
#endif
#endif
#endif
