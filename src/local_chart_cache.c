/* Local chart cache: sparse raster and exact tile IDs, no gameplay state.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 20
#include <stdint.h>
#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>
#include "local_chart_cache.h"
#include "local_chart_prepare.h"
#ifdef ST_LOCAL_CACHE_ENABLED
typedef char cache_fits_bank[(ST_LOCAL_CACHE_KEY_OFFSET+ST_LOCAL_CACHE_KEY_BYTES<=4096u)?1:-1];
#ifdef ST_LOCAL_MARKER_CACHE_ENABLED
typedef char markers_fit_bank[(ST_LOCAL_MARKER_CACHE_BYTES<=4096u)?1:-1];
#endif
static uint8_t valid;
#ifdef ST_LOCAL_PACKED_CACHE
static uint8_t packed_count;
#endif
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
void st_local_cache_reset(void) ST_GAME_BANKED {
    valid=0u;
#ifdef ST_LOCAL_PRECACHE_PREVIEW
    st_local_precache_reset();
#endif
}
#ifdef ST_LOCAL_PRECACHE_PREVIEW
uint8_t st_local_cache_ready(void) ST_GAME_BANKED {return valid;}
#endif
#ifdef ST_LOCAL_CONTEXT_CACHE_ENABLED
/* The caller supplies every non-derived byte of the exact raster key.
 * Reuse is confined to the same landed visit: controller invalidation
 * handles new/resumed careers, encounters and every successful voyage.
 * The ordered quest list is compared byte-for-byte, never hashed. */
uint8_t st_local_cache_match_context(const uint8_t *key) ST_GAME_BANKED {
    uint8_t stored[ST_LOCAL_CACHE_KEY_BYTES];
    if(!valid)return 0u;
    st_local_cache_copy(stored,ST_LOCAL_CACHE_KEY_OFFSET,sizeof(stored),1u);
    if(memcmp(stored,key,5u) ||
       memcmp(stored+5u+ST_MAP_REACHABLE_BYTES,key+5u+ST_MAP_REACHABLE_BYTES,ST_MAP_QUEST_MAX)){
        valid=0u;return 0u;
    }
    return 1u;
}
#else
uint8_t st_local_cache_match(const uint8_t *key) ST_GAME_BANKED {
    uint8_t stored[ST_LOCAL_CACHE_KEY_BYTES];
    if(!valid)return 0u;
    st_local_cache_copy(stored,ST_LOCAL_CACHE_KEY_OFFSET,sizeof(stored),1u);
    if(memcmp(stored,key,sizeof(stored))){valid=0u;return 0u;}
    return 1u;
}
#endif
void st_local_cache_seal(uint8_t *key
#ifdef ST_LOCAL_PACKED_CACHE
    ,uint8_t count
#endif
) ST_GAME_BANKED {
#ifdef ST_LOCAL_PACKED_CACHE
    packed_count=count;
#endif
    st_local_cache_copy(key,ST_LOCAL_CACHE_KEY_OFFSET,ST_LOCAL_CACHE_KEY_BYTES,0u);
    valid=1u;
}
#ifndef ST_LOCAL_CACHE_DMA_REFERENCE
/* One blocking CGB GDMA transaction, invoked only in an early VBlank
 * with interrupts already disabled and VBK=1. Read every argument
 * before switching the stack's WRAM window. No CALL, PUSH, POP or
 * stack access until bank 1 is restored. Source and destination are
 * 16-byte aligned; short chunks <=64, final chunk <=106. Export
 * the entry for native ROM hooks. The longer transfer requires a
 * narrower final scanline window; the old four-part path is retained. */
uint16_t st_local_cache_dma_chunk(uint16_t source,uint16_t destination,
                                  uint16_t count) __sdcccall(0) __naked {
    __asm
        ldhl sp,#2
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld c,(hl)
        inc hl
        ld b,(hl)
        inc hl
        ld a,(hl)
        dec a
        ld l,a
        ld a,d
        ld (0xff51),a
        ld a,e
        ld (0xff52),a
        ld a,b
        and #0x1f
        ld (0xff53),a
        ld a,c
        ld (0xff54),a
        ; Final LY check AFTER register setup, with IME still off.
        ; 64 blocks take ~4.5 scanlines; a check at line 147
        ; leaves >1 scanline margin even if the write begins at 148.
        ld a,(0xff44)
        cp #143
        jr nz,st_local_cache_dma_check
        ; The caller may enter on the final visible line. Wait at most
        ; that one line with IME off, before the VBlank ISR can run.
st_local_cache_dma_wait:
        ld a,(0xff40)
        bit 7,a
        jr z,st_local_cache_dma_abort
        ld a,(0xff44)
        cp #143
        jr z,st_local_cache_dma_wait
st_local_cache_dma_check:
        cp #144
        jr c,st_local_cache_dma_abort
        cp #148
        jr nc,st_local_cache_dma_abort
#ifndef ST_LOCAL_CACHE_COALESCE_REFERENCE
        ; L contains count-1. For 65..106 blocks check LY again.
        ; 106 blocks occupy ~7.44 scanlines at normal speed.
        ; A check in 144, even starting just in 145, leaves
        ; >1.5 scanlines before the next visible line.
        ld a,l
        cp #64
        jr c,st_local_cache_dma_ready
        ld a,(0xff44)
        cp #145
        jr nc,st_local_cache_dma_abort
st_local_cache_dma_ready:
#endif
        ld a,#4
        ld (0xff70),a
        ld a,l
        .globl _st_local_cache_dma_write
_st_local_cache_dma_write::
        ld (0xff55),a
        ld a,#1
        ld (0xff70),a
        ld de,#1
        ret
st_local_cache_dma_abort:
        ld de,#0
        ret
    __endasm;
}
/* Wait with IME enabled until the last visible line or an already
 * usable VBlank. Poll LY instead of waiting on the VBlank callback:
 * the callback can return after the transfer window. IRQs are masked
 * only for the final line, register setup and blocking GDMA.
 * The LCD must remain on; leaving the window uses the CPU fallback. */
static uint8_t local_dma_wait(uint8_t count){
    uint8_t line=LY_REG;
#ifdef ST_LOCAL_CACHE_COALESCE_REFERENCE
    uint8_t latest=146u;
    (void)count;
#else
    uint8_t latest=count>64u?144u:146u;
#endif
    if(line>=143u && line<=latest)return 1u;
    if(line>latest){
        do{
            if(!(LCDC_REG&0x80u))return 0u;
            line=LY_REG;
        }while(line>latest);
    }
    while(line<143u){
        if(!(LCDC_REG&0x80u))return 0u;
        line=LY_REG;
    }
    return line<=latest+1u;
}
/* Transfer the chart-owned 234 tile slots directly from bank 4.
 * Unmapped slots need not contain initialized cache data: no chart
 * cell references them (blank tile 234 is uploaded independently).
 * Other pages establish their own patterns before displaying them.
 * The original four-chunk path splits at 64/128/192. The candidate
 * coalesces the last 64+42 into 106 blocks, still respecting the signed
 * BG boundary at 128. Short chunks retain the old window; the long
 * chunk may start only in the much earlier checked window. LCD stays
 * enabled. Any failure takes the existing sparse CPU fallback. */
#ifdef ST_LOCAL_COLD_DMA_ENABLED
static uint8_t local_cache_dma_transfer(uint8_t total){
#else
uint8_t st_local_cache_try_dma(void) ST_GAME_BANKED {
#endif
    uint16_t tile,source,destination;
    uint8_t count,done,attempt;
#ifndef ST_LOCAL_COLD_DMA_ENABLED
#ifdef ST_LOCAL_PACKED_CACHE
    uint8_t total=packed_count;
#else
    const uint8_t total=ST_LOCAL_CACHE_COLS*ST_LOCAL_CACHE_ROWS;
#endif
    if(!valid || _cpu!=CGB_TYPE ||
#else
    if(_cpu!=CGB_TYPE ||
#endif
#ifndef ST_ALWAYS_DOUBLE_SPEED
       (KEY1_REG&0x80u) ||
#endif
       !(LCDC_REG&0x80u) || !(HDMA5_REG&0x80u) ||
       (SVBK_REG&7u)>1u)return 0u;
    for(tile=0u;tile<total;tile+=count){
        count=(uint8_t)(total-tile);
#ifdef ST_LOCAL_CACHE_COALESCE_REFERENCE
        if(count>64u)count=64u;
#else
#ifdef ST_LOCAL_PACKED_CACHE
        /* Dense prefix: use one window whenever <=106 tiles, and
         * split safely at the signed BG addressing discontinuity. */
        if(tile<128u && count>128u-tile)count=(uint8_t)(128u-tile);
#else
        if(tile<128u && count>64u)count=64u;
#endif
        if(count>106u)count=106u;
#endif
        source=0xd000u+(tile<<4u);
        if(LCDC_REG&0x10u)destination=0x8000u+(tile<<4u);
        else destination=(tile<128u?0x9000u:0x8800u)+((tile&127u)<<4u);
        /* Recheck after IRQ masking and all register setup, not at
         * VBlank callback return. If a window was interrupted/late,
         * try once more; never delay or weaken the sparse CPU fallback. */
        done=0u;
        for(attempt=0u;attempt<2u && !done;attempt++){
            if(!local_dma_wait(count))continue;
            disable_interrupts();
            if((LCDC_REG&0x80u) && (HDMA5_REG&0x80u) &&
               (SVBK_REG&7u)<=1u){
                VBK_REG=VBK_ATTRIBUTES;
                done=st_local_cache_dma_chunk(source,destination,count)!=0u &&
                    (HDMA5_REG&0x80u)!=0u;
            }
            VBK_REG=VBK_TILES;
            enable_interrupts();
        }
        if(!done)return 0u;
    }
    return 1u;
}
#ifdef ST_LOCAL_COLD_DMA_ENABLED
uint8_t st_local_cache_try_dma(void) ST_GAME_BANKED {
    return valid && local_cache_dma_transfer(packed_count);
}
uint8_t st_local_cache_publish_raster(uint8_t count) ST_GAME_BANKED {
    if(valid || count>ST_LOCAL_CACHE_COLS*ST_LOCAL_CACHE_ROWS)return 0u;
    return local_cache_dma_transfer(count);
}
#endif
#endif
#endif
