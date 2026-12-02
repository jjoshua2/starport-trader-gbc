/* Local chart cache: sparse raster and exact tile IDs, no gameplay state.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 20
#include <stdint.h>
#include <string.h>
#include "local_chart_cache.h"
#ifdef ST_LOCAL_CACHE_ENABLED
typedef char cache_fits_bank[(ST_LOCAL_CACHE_KEY_OFFSET+ST_LOCAL_CACHE_KEY_BYTES<=4096u)?1:-1];
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
typedef char markers_fit_bank[(ST_LOCAL_MARKER_CACHE_BYTES<=4096u)?1:-1];
#endif
static uint8_t valid;
#define ST_WRAM_COPY_BANK 4
#define ST_WRAM_COPY_CHUNK local_cache_chunk
#include "wram_copy.h"
void st_local_cache_copy(uint8_t *live,uint16_t offset,uint16_t size,uint8_t restore) ST_GAME_BANKED {
    while(size){
        uint16_t count=size>128u?128u:size,addr=(uint16_t)live;
        if(addr<0xd000u && 0xd000u-addr<count)count=0xd000u-addr;
        local_cache_chunk(live,(uint8_t *)(0xd000u+offset),count,restore);
        size-=count;offset+=count;live+=count;
    }
}
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
#define ST_WRAM_COPY_BANK 6
#define ST_WRAM_COPY_CHUNK marker_cache_chunk
#include "wram_copy.h"
void st_local_marker_copy(uint8_t *live,uint16_t offset,uint16_t size,uint8_t restore) ST_GAME_BANKED {
    while(size){
        uint16_t count=size>128u?128u:size,addr=(uint16_t)live;
        if(addr<0xd000u && 0xd000u-addr<count)count=0xd000u-addr;
        marker_cache_chunk(live,(uint8_t *)(0xd000u+offset),count,restore);
        size-=count;offset+=count;live+=count;
    }
}
#endif
void st_local_cache_reset(void) ST_GAME_BANKED {valid=0u;}
uint8_t st_local_cache_match(const uint8_t *key) ST_GAME_BANKED {
    uint8_t stored[ST_LOCAL_CACHE_KEY_BYTES];
    if(!valid)return 0u;
    st_local_cache_copy(stored,ST_LOCAL_CACHE_KEY_OFFSET,sizeof(stored),1u);
    if(memcmp(stored,key,sizeof(stored))){valid=0u;return 0u;}
    return 1u;
}
void st_local_cache_seal(uint8_t *key) ST_GAME_BANKED {
    st_local_cache_copy(key,ST_LOCAL_CACHE_KEY_OFFSET,ST_LOCAL_CACHE_KEY_BYTES,0u);
    valid=1u;
}
#endif
