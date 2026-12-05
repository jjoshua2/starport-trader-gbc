#ifdef __SDCC
#pragma bank 7
#endif
/* Two-slot SRAM save encoding and CRC-16/CCITT.
 * The unmodified second slot survives interrupted writes to the first.
 * Space Trader adaptation under GPL-2.0-or-later.
 */
#include "save_codec.h"
#include "career.h"
#include "news.h"
#include "crew.h"
#include "campaign.h"
#include "boss_quests.h"
#include "experiment.h"
#include "rare_encounters.h"
#include "mercenary.h"
#include "cargo_quests.h"
#include <stdint.h>
#include <string.h>

#define ST_SAVE_NO_SLOT 2u
#define ST_SCORE_ENDING_OFFSET (ST_SCORE_MAX_NAME+1u)
#define ST_SCORE_DIFFICULTY_OFFSET (ST_SCORE_ENDING_OFFSET+1u)
#define ST_SCORE_DAYS_OFFSET (ST_SCORE_DIFFICULTY_OFFSET+1u)
#define ST_SCORE_WORTH_OFFSET (ST_SCORE_DAYS_OFFSET+2u)
/* CRC-16/CCITT: identical polynomial and byte ordering. For input index
 * i = old CRC high XOR next byte, the table encodes the zero-seed CRC
 * of i. Low bytes first, high bytes exactly 256 bytes later. The preferred link layout
 * is page-aligned in bank 7, with a safe generic fallback.
 * Generated as mix=i^(i>>4), word=(mix<<12)^(mix<<5)^mix.
 */
static uint16_t crc_step(uint16_t crc,uint8_t byte){
    uint8_t mix=(uint8_t)((crc>>8)^byte);
    mix^=(uint8_t)(mix>>4);
    return (uint16_t)((crc<<8)^((uint16_t)mix<<12)^((uint16_t)mix<<5)^mix);
}
#ifdef __SDCC
extern const uint8_t st_crc16_lookup[512];
/* 16-byte groups amortize loop-counter loads. HL is input, BC is CRC,
 * DE is the table pointer. All accesses remain volatile reads. Oldcall
 * ABI passes stack arguments at +2 and returns the 16-bit CRC in DE.
 * No WRAM allocation or interrupt masking; table is ROM, not SRAM.
 */
static uint16_t crc_groups(const volatile uint8_t *src,uint16_t groups,uint16_t crc) __sdcccall(0) __naked {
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
        push de
        ld e,(hl)
        inc hl
        ld d,(hl)
        pop hl
        ld a,b
        or c
        ret z
        push bc
        ld b,d
        ld c,e
        ld de,#_st_crc16_lookup
        ld a,e
        or a
        jp nz,010$
        ; Fast path: D stays on the low-byte page between lookups.
        ; Alternate CRC register roles; after every even byte B is high.
030$:
        ld a,(hl+)
        xor b
        ld e,a
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,a
        dec d
        ld a,(hl+)
        xor c
        ld e,a
        ld a,(de)
        ld c,a
        inc d
        ld a,(de)
        xor b
        ld b,a
        dec d
        ld a,(hl+)
        xor b
        ld e,a
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,a
        dec d
        ld a,(hl+)
        xor c
        ld e,a
        ld a,(de)
        ld c,a
        inc d
        ld a,(de)
        xor b
        ld b,a
        dec d
        ld a,(hl+)
        xor b
        ld e,a
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,a
        dec d
        ld a,(hl+)
        xor c
        ld e,a
        ld a,(de)
        ld c,a
        inc d
        ld a,(de)
        xor b
        ld b,a
        dec d
        ld a,(hl+)
        xor b
        ld e,a
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,a
        dec d
        ld a,(hl+)
        xor c
        ld e,a
        ld a,(de)
        ld c,a
        inc d
        ld a,(de)
        xor b
        ld b,a
        dec d
        ld a,(hl+)
        xor b
        ld e,a
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,a
        dec d
        ld a,(hl+)
        xor c
        ld e,a
        ld a,(de)
        ld c,a
        inc d
        ld a,(de)
        xor b
        ld b,a
        dec d
        ld a,(hl+)
        xor b
        ld e,a
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,a
        dec d
        ld a,(hl+)
        xor c
        ld e,a
        ld a,(de)
        ld c,a
        inc d
        ld a,(de)
        xor b
        ld b,a
        dec d
        ld a,(hl+)
        xor b
        ld e,a
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,a
        dec d
        ld a,(hl+)
        xor c
        ld e,a
        ld a,(de)
        ld c,a
        inc d
        ld a,(de)
        xor b
        ld b,a
        dec d
        ld a,(hl+)
        xor b
        ld e,a
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,a
        dec d
        ld a,(hl+)
        xor c
        ld e,a
        ld a,(de)
        ld c,a
        inc d
        ld a,(de)
        xor b
        ld b,a
        dec d
        ; Decrement the group counter on stack, preserving input and CRC.
        push hl
        ldhl sp,#2
        ld a,(hl)
        sub #1
        ld (hl+),a
        ld a,(hl)
        sbc #0
        ld (hl),a
        or a
        jr nz,040$
        dec hl
        or (hl)
040$:
        pop hl
        jp nz,030$
        pop de
        ld d,b
        ld e,c
        ret

        ; Portable fallback if a future linker changes table alignment.
010$:
        ld a,(hl+)
        xor b
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,101$
        inc d
101$:
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,a
        ld a,(hl+)
        xor c
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,102$
        inc d
102$:
        ld a,(de)
        ld c,a
        inc d
        ld a,(de)
        xor b
        ld b,a
        ld a,(hl+)
        xor b
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,103$
        inc d
103$:
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,a
        ld a,(hl+)
        xor c
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,104$
        inc d
104$:
        ld a,(de)
        ld c,a
        inc d
        ld a,(de)
        xor b
        ld b,a
        ld a,(hl+)
        xor b
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,105$
        inc d
105$:
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,a
        ld a,(hl+)
        xor c
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,106$
        inc d
106$:
        ld a,(de)
        ld c,a
        inc d
        ld a,(de)
        xor b
        ld b,a
        ld a,(hl+)
        xor b
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,107$
        inc d
107$:
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,a
        ld a,(hl+)
        xor c
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,108$
        inc d
108$:
        ld a,(de)
        ld c,a
        inc d
        ld a,(de)
        xor b
        ld b,a
        ld a,(hl+)
        xor b
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,109$
        inc d
109$:
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,a
        ld a,(hl+)
        xor c
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,110$
        inc d
110$:
        ld a,(de)
        ld c,a
        inc d
        ld a,(de)
        xor b
        ld b,a
        ld a,(hl+)
        xor b
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,111$
        inc d
111$:
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,a
        ld a,(hl+)
        xor c
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,112$
        inc d
112$:
        ld a,(de)
        ld c,a
        inc d
        ld a,(de)
        xor b
        ld b,a
        ld a,(hl+)
        xor b
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,113$
        inc d
113$:
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,a
        ld a,(hl+)
        xor c
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,114$
        inc d
114$:
        ld a,(de)
        ld c,a
        inc d
        ld a,(de)
        xor b
        ld b,a
        ld a,(hl+)
        xor b
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,115$
        inc d
115$:
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,a
        ld a,(hl+)
        xor c
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,116$
        inc d
116$:
        ld a,(de)
        ld c,a
        inc d
        ld a,(de)
        xor b
        ld b,a
        ; Decrement the group counter on stack, preserving input and CRC.
        push hl
        ldhl sp,#2
        ld a,(hl)
        sub #1
        ld (hl+),a
        ld a,(hl)
        sbc #0
        ld (hl),a
        or a
        jr nz,020$
        dec hl
        or (hl)
020$:
        pop hl
        jp nz,010$
        pop de
        ld d,b
        ld e,c
        ret
    __endasm;
}
static uint16_t crc_block(const volatile uint8_t *src,uint16_t length,uint16_t crc){
    uint16_t groups=length>>4;
    if(groups){
        crc=crc_groups(src,groups,crc);
        src+=groups<<4;
        length&=15u;
    }
    while(length--)crc=crc_step(crc,*src++);
    return crc;
}
/* Volatile copies in eight-byte groups. Preserve write order and the
 * final commit marker protocol. Same oldcall stack ABI as the CRC loop. */
static void copy_bytes(volatile uint8_t *dst,const volatile uint8_t *src,uint16_t length) __sdcccall(0) __naked {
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
        push bc
        ld c,(hl)
        inc hl
        ld b,(hl)
        pop hl
        ; First copy length modulo 8.
        ld a,c
        and #7
        jr z,003$
002$:
        push af
        ld a,(hl+)
        ld (de),a
        inc de
        pop af
        dec a
        jr nz,002$
003$:
        ; Divide 16-bit length by 8, then count groups in pages.
        srl b
        rr c
        srl b
        rr c
        srl b
        rr c
        ld a,b
        or c
        ret z
        ld a,c
        or a
        jr z,004$
        inc b
004$:
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        dec c
        jr nz,004$
        dec b
        jr nz,004$
        ret
    __endasm;
}
#else
static uint16_t crc_block(const volatile uint8_t *src,uint16_t length,uint16_t crc){
    while(length--)crc=crc_step(crc,*src++);
    return crc;
}
static void copy_bytes(volatile uint8_t *dst,const volatile uint8_t *src,uint16_t length){
    while(length--)*dst++=*src++;
}
#endif
#ifdef __SDCC
/* The live SM83 structure has an eight-byte world prefix followed by
 * ten little-endian 16-bit stocks. Unroll one world at a time; avoid
 * expensive indexed 16-bit loads and a banked copy call for each row.
 * Keep host C reference routines and test the actual ROM against them. */
typedef char st_stock_fast_layout[(ST_SAVE_WORLD_PREFIX_BYTES==8u && ST_GOODS==10u)?1:-1];
#ifdef ST_SAVE_RUN_REFERENCE
static void write_world(volatile uint8_t *dst,const STSystem *w,uint8_t *high) __sdcccall(0) __naked {
    __asm
        ldhl sp,#2
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld c,(hl)
        inc hl
        ld b,(hl)
        ld h,b
        ld l,c
        ld b,#0
        ; Copy the unchanged world metadata.
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ; Copy low bytes and OR all high bytes for sparse row detection.
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        ldhl sp,#6
        ld e,(hl)
        inc hl
        ld d,(hl)
        ld a,b
        ld (de),a
        ret
    __endasm;
}
#else
/* Copy consecutive compact world rows directly to the unpublished
 * record. Stop AFTER the first row with a nonzero high stock byte.
 * Oldcall: dst SP+2, source SP+4, count SP+6 (1..120).
 * Return D=1 when a high row was encountered, E=remaining row count;
 * DE=0 when all rows were written without overflow. C counts rows,
 * B ORs the ten high bytes, HL/DE advance through both layouts.
 * No calls, persistent scratch, IRQ masking or mapper changes.
 */
static uint16_t write_world_run(volatile uint8_t *dst,const STSystem *w,uint8_t count) __sdcccall(0) __naked {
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
        ld h,b
        ld l,c
        ld c,a
001$:
        ld b,#0
        ; Copy the unchanged world metadata.
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ; Copy low bytes and OR all high bytes for sparse row detection.
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        or b
        ld b,a
        dec c
        ld a,b
        or a
        jr nz,002$
        ld a,c
        or a
        jr nz,001$
        ld de,#0
        ret
002$:
        ld d,#1
        ld e,c
        ret
    __endasm;
}
#endif
static void read_world(STSystem *w,const volatile uint8_t *src) __sdcccall(0) __naked {
    __asm
        ldhl sp,#2
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld c,(hl)
        inc hl
        ld b,(hl)
        ld h,b
        ld l,c
        ld c,#0
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ; Expand the low bytes and clear the old high bytes.
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,c
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,c
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,c
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,c
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,c
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,c
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,c
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,c
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,c
        ld (de),a
        inc de
        ld a,(hl+)
        ld (de),a
        inc de
        ld a,c
        ld (de),a
        inc de
        ret
    __endasm;
}
#else
static void write_world(volatile uint8_t *dst,const STSystem *w,uint8_t *high){
    uint8_t j;
    *high=0u;
    copy_bytes(dst,(const uint8_t *)w,ST_SAVE_WORLD_PREFIX_BYTES);
    for(j=0u;j<ST_GOODS;j++){
        uint16_t qty=w->stock[j];
        dst[ST_SAVE_WORLD_PREFIX_BYTES+j]=(uint8_t)qty;
        *high|=(uint8_t)(qty>>8);
    }
}
static void read_world(STSystem *w,const volatile uint8_t *src){
    uint8_t j;
    copy_bytes((uint8_t *)w,src,ST_SAVE_WORLD_PREFIX_BYTES);
    for(j=0u;j<ST_GOODS;j++)w->stock[j]=src[ST_SAVE_WORLD_PREFIX_BYTES+j];
}
#endif
/* No scratch galaxy or additional WRAM: encode/decode directly between
 * the live game and the target SRAM record. Sparse rows carry the high
 * bytes of every commodity in a world that needs them. */
static uint8_t write_game(volatile uint8_t *dst,const STGame *g){
    const STSystem *w=g->galaxy.systems;
    volatile uint8_t *ext=dst+ST_SAVE_WORLD_BLOCK_BYTES;
    volatile uint8_t *tail=ext+ST_SAVE_STOCK_OVERFLOW_BYTES;
    uint8_t j;
#if defined(__SDCC) && !defined(ST_SAVE_RUN_REFERENCE)
    uint8_t left=ST_SYSTEMS;
    while(left){
        uint16_t result=write_world_run(dst,w,left);
        uint8_t remaining=(uint8_t)result;
        if(result>>8){
            uint8_t written=(uint8_t)(left-remaining);
            const STSystem *overflow=w+(written-1u);
            /* The last low row has already been written. Keep its exact
             * ascending overflow index and reject an eighth high row
             * before touching the tail/CRC/publication marker. */
            if(ext==tail)return 0u;
            *ext++=(uint8_t)(ST_SYSTEMS-remaining-1u);
            for(j=0u;j<ST_GOODS;j++)*ext++=(uint8_t)(overflow->stock[j]>>8);
            if(remaining){
                w+=written;
                dst+=(uint16_t)written*ST_SAVE_WORLD_BYTES;
            }
        }
        left=remaining;
    }
#else
    uint8_t i;
    for(i=0u;i<ST_SYSTEMS;i++,w++,dst+=ST_SAVE_WORLD_BYTES){
        uint8_t high;
        write_world(dst,w,&high);
        if(high){
            /* Invalid/future state outside the proven capacity: refuse to
             * publish, never truncate or overwrite the latest valid copy. */
            if(ext==tail)return 0u;
            *ext++=i;
            for(j=0u;j<ST_GOODS;j++)*ext++=(uint8_t)(w->stock[j]>>8);
        }
    }
#endif
    while(ext<tail){
        *ext++=ST_SYSTEMS; /* unused row; outside the valid world range */
        for(j=0u;j<ST_GOODS;j++)*ext++=0u;
    }
    copy_bytes(tail,(const uint8_t *)g+ST_SAVE_WORLD_RAW_BYTES,
               sizeof(STGame)-ST_SAVE_WORLD_RAW_BYTES);
    return 1u;
}
static uint8_t read_game(STGame *g,const volatile uint8_t *src){
    STSystem *w=g->galaxy.systems;
    const volatile uint8_t *ext=src+ST_SAVE_WORLD_BLOCK_BYTES;
    uint8_t i,j,prior=0u,unused=0u;
    for(i=0u;i<ST_SYSTEMS;i++,w++,src+=ST_SAVE_WORLD_BYTES){
        read_world(w,src);
        /* CRC proves integrity, not semantic validity. These values index
         * market, encounter and display tables, even for distant worlds. */
        if(w->market.tech>=ST_TECH_LEVELS || w->market.politics>=ST_POLITICS ||
           w->market.status>=8u || w->market.resource>=13u || w->market.size>=5u)
            return 0u;
    }
    for(i=0u;i<ST_SAVE_STOCK_OVERFLOW_ROWS;i++,ext+=ST_SAVE_STOCK_OVERFLOW_ROW_BYTES){
        uint8_t world=ext[0],high=0u;
        if(world==ST_SYSTEMS){
            unused=1u;
            for(j=0u;j<ST_GOODS;j++)if(ext[1u+j])return 0u;
            continue;
        }
        /* A canonical row has a unique ascending index and at least one
         * high byte. Validate before using its index, even after CRC. */
        if(world>=ST_SYSTEMS || unused || (i && world<=prior))return 0u;
        prior=world;
        w=&g->galaxy.systems[world];
        for(j=0u;j<ST_GOODS;j++){
            uint8_t byte=ext[1u+j];
            high|=byte;
            w->stock[j]|=(uint16_t)((uint16_t)byte<<8);
        }
        if(!high)return 0u;
    }
    copy_bytes((uint8_t *)g+ST_SAVE_WORLD_RAW_BYTES,ext,
               sizeof(STGame)-ST_SAVE_WORLD_RAW_BYTES);
    for(i=0u;i<ST_WORMHOLES;i++)if(g->galaxy.wormholes[i]>=ST_SYSTEMS)return 0u;
    return 1u;
}
static uint16_t read16(const volatile uint8_t *buf,uint16_t off){
    return (uint16_t)((uint16_t)buf[off] | ((uint16_t)buf[off+1u]<<8));
}
static uint32_t read32(const volatile uint8_t *buf,uint16_t off){
    uint32_t x;
    x=read16(buf,off);
    x|=(uint32_t)read16(buf,(uint16_t)(off+2u))<<16;
    return x;
}
static void write16(volatile uint8_t *buf,uint16_t off,uint16_t v){
    buf[off]=(uint8_t)v;buf[off+1u]=(uint8_t)(v>>8);
}
static void write32(volatile uint8_t *buf,uint16_t off,uint32_t v){
    write16(buf,off,(uint16_t)v);
    write16(buf,(uint16_t)(off+2u),(uint16_t)(v>>16));
}
static uint16_t slot_checksum(const volatile uint8_t *s){
    uint16_t crc=crc_block(s+4u,8u,0xffffu);
    return crc_block(s+ST_SAVE_HEADER_BYTES,ST_SAVE_PAYLOAD_BYTES,crc);
}
/* Header checks only identify candidates. Never trust their contents until CRC
 * passes, including the sequence number which is covered by that CRC. */
static uint8_t slot_header(const volatile uint8_t *s){
    return s[0]=='S' && s[1]=='T' && s[2]=='G' && s[3]=='1' &&
           read16(s,4u)==ST_SAVE_VERSION &&
           read16(s,6u)==ST_SAVE_PAYLOAD_BYTES;
}
uint8_t st_save_slot_valid(const volatile uint8_t *s,uint32_t *seq) ST_SAVE_BANKED {
    if(!slot_header(s) || slot_checksum(s)!=read16(s,12u))return 0;
    if(seq)*seq=read32(s,8u);
    return 1;
}
static uint8_t newest_slot(const volatile uint8_t *ram,uint32_t *seq){
    const volatile uint8_t *other=ram+ST_SAVE_SLOT_BYTES;
    uint8_t h0=slot_header(ram),h1=slot_header(other);
    uint32_t n0=h0?read32(ram,8u):0u,n1=h1?read32(other,8u):0u;
    /* Usually both records are present and only the latest needs a CRC.
     * If its CRC fails, validate the older record before using it. This
     * preserves wraparound/tie ordering and never overwrites the sole valid
     * record, even if a corrupted sequence made a bad record look newer. */
    if(h1 && (!h0 || (int32_t)(n1-n0)>0)){
        if(slot_checksum(other)==read16(other,12u)){
            if(seq)*seq=n1;
            return 1u;
        }
        h1=0u;
    }
    if(h0 && slot_checksum(ram)==read16(ram,12u)){
        if(seq)*seq=n0;
        return 0u;
    }
    if(h1 && slot_checksum(other)==read16(other,12u)){
        if(seq)*seq=n1;
        return 1u;
    }
    return ST_SAVE_NO_SLOT;
}
uint8_t st_save_has_slots(const volatile uint8_t *ram) ST_SAVE_BANKED {
    return newest_slot(ram,0)!=ST_SAVE_NO_SLOT;
}
uint8_t st_save_status_slots(const volatile uint8_t *ram) ST_SAVE_BANKED {
    uint8_t index=newest_slot(ram,0);
    uint16_t offset;
    if(index==ST_SAVE_NO_SLOT)return ST_SAVE_EMPTY;
    offset=(uint16_t)ST_SAVE_FIELD_OFFSET(index,game_over);
    return ram[offset] ? ST_SAVE_RESULT : ST_SAVE_ACTIVE;
}
uint8_t st_save_summary_slots(const volatile uint8_t *ram,char name[ST_SCORE_MAX_NAME+1u],uint16_t *days) ST_SAVE_BANKED {
    uint8_t index=newest_slot(ram,0),i;
    uint16_t offset;
    name[0]=0;*days=0;
    if(index==ST_SAVE_NO_SLOT)return ST_SAVE_EMPTY;
    offset=(uint16_t)ST_SAVE_FIELD_OFFSET(index,commander_name);
    for(i=0;i<ST_SCORE_MAX_NAME && ram[offset+i];i++)name[i]=(char)ram[offset+i];
    name[i]=0;
    *days=read16(ram,(uint16_t)ST_SAVE_FIELD_OFFSET(index,days));
    return ram[ST_SAVE_FIELD_OFFSET(index,game_over)] ? ST_SAVE_RESULT : ST_SAVE_ACTIVE;
}
/* Bounded, case-insensitive comparison with the name bytes in the newest
 * CRC-valid record. Do not mutate SRAM or load a full game for naming. */
static uint8_t same_saved_name(const volatile uint8_t *src,const char *name){
    uint8_t i,a,b;
    for(i=0u;i<ST_SCORE_MAX_NAME;i++){
        a=src[i];b=(uint8_t)name[i];
        if(a>='a' && a<='z')a-=32u;
        if(b>='a' && b<='z')b-=32u;
        if(a!=b)return 0u;
        if(!a)return 1u;
    }
    return name[ST_SCORE_MAX_NAME]==0;
}
uint8_t st_save_name_used_slots(const volatile uint8_t *ram,const char *name) ST_SAVE_BANKED {
    uint8_t index=newest_slot(ram,0),i,count;
    if(index==ST_SAVE_NO_SLOT || !name || !name[0])return 0u;
    if(same_saved_name(ram+ST_SAVE_FIELD_OFFSET(index,commander_name),name))return 1u;
    for(i=0u;i<ST_SCORE_HIGHSCORES;i++)
        if(same_saved_name(ram+ST_SAVE_SCORE_OFFSET(index)+(uint16_t)i*ST_SAVE_SCORE_ENTRY_BYTES,name))return 1u;
    count=ram[ST_SAVE_PROGRESS_OFFSET(index)+6u];
    if(count>ST_LEGACY_ENTRIES)count=ST_LEGACY_ENTRIES;
    for(i=0u;i<count;i++)
        if(same_saved_name(ram+ST_SAVE_LEGACY_OFFSET(index)+(uint16_t)i*ST_LEGACY_ENTRY_BYTES,name))return 1u;
    return 0u;
}
/* The caller has verified the candidate header and CRC. Decode directly
 * into the existing game buffer, including on a fallback; no second STGame. */
static uint8_t load_record(STGame *g,const volatile uint8_t *slot){
    uint8_t tanks;
    if(!read_game(g,slot+ST_SAVE_HEADER_BYTES))return 0;
    if(g->criminal_quote_bits>>ST_GOODS || (g->preferences&~ST_PREF_MASK) ||
       (g->preferences&ST_PREF_SPEED_MASK)==ST_PREF_SPEED_MASK || g->leave_empty>ST_LEAVE_EMPTY_MAX ||
       (g->combat_options&~ST_COMBAT_OPTIONS_MASK))return 0;
    {uint8_t tips=g->career_extension[ST_SERVICE_TIP_BYTE];
     if((tips&0xc0u) || (tips&7u)>ST_SERVICE_TIP_KNOWN || ((tips>>3)&7u)>ST_SERVICE_TIP_KNOWN)return 0;}
    if(g->current>=ST_SYSTEMS || g->difficulty>=ST_DIFFICULTIES ||
       g->ship_type>=ST_BUYABLE_SHIPS ||
       !st_career_name_valid(g->commander_name) ||
       g->trader_skill<1u || g->trader_skill>12u ||
       g->commander_pilot<1u || g->commander_pilot>10u ||
       g->commander_fighter<1u || g->commander_fighter>10u ||
       g->commander_trader<1u || g->commander_trader>10u ||
       g->commander_engineer<1u || g->commander_engineer>10u ||
       (uint16_t)g->commander_pilot+g->commander_fighter+
           g->commander_trader+g->commander_engineer<((g->difficulty>=3u && (g->rare_seen&ST_RARE_OLD_SEEN))?19:20) ||
       !st_boss_valid(g) || !st_scarab_valid(g) || !st_experiment_valid(g) || !st_rare_valid(g) || !st_campaign_valid(g) || !st_campaign_wild_valid(g) || !st_cargo_quests_valid(g) || g->news_paid>1u || (g->port_news & ~ST_PORT_NEWS_MASK) ||
       !st_crew_valid(g) ||
       g->trader_skill!=st_game_effective_skill(g,ST_SKILL_TRADER) ||
       g->services.escape_pod>1u || g->services.insurance>g->services.escape_pod ||
       (!g->services.insurance && g->services.no_claim) ||
       g->hull>st_game_hull_max(g) ||
       g->game_over>ST_CAREER_CHARTERED ||
       g->encounter.active>1u || (g->game_over && g->encounter.active) ||
       g->encounter.ticks_left>ST_ROUTE_ROLLS || g->encounter.inspected>1u || g->encounter.arrival_pending>1u || g->encounter.raided>1u ||
       g->encounter.session.police_pass>1u || g->encounter.session.opponent_surrendered>1u ||
       (g->encounter.session.opponent_surrendered && !g->encounter.session.opponent_fleeing) ||
       (g->encounter.orbit_offer!=ST_ENC_ACTION_IGNORE && g->encounter.orbit_offer!=ST_ENC_ACTION_BUY &&
        g->encounter.orbit_offer!=ST_ENC_ACTION_SELL) ||
       /* Finished turns are resolved synchronously before saving; only a
        * live contact, wreck decision or boarding menu can be resumed. */
       (g->encounter.active && (g->encounter.session.difficulty>=ST_DIFFICULTIES ||
        g->encounter.session.hostile>1u || g->encounter.session.opponent_fleeing>1u ||
        g->encounter.session.provoked>1u ||
        (g->encounter.session.phase!=ST_ENC_ACTIVE &&
         g->encounter.session.phase!=ST_ENC_WON &&
         g->encounter.session.phase!=ST_ENC_BOARDING))) ||
       (g->encounter.active && g->encounter.session.phase==ST_ENC_BOARDING &&
        g->encounter.kind!=ST_ENC_PIRATE && g->encounter.kind!=ST_ENC_TRADER) ||
       (g->encounter.active && (g->encounter.kind<ST_ENC_PIRATE ||
                                g->encounter.kind>ST_ENC_CUSTOMS ||
                                (g->encounter.kind==ST_ENC_MANTIS &&
                                 (g->encounter.session.opponent.kind!=ST_ENC_MANTIS ||
                                  g->encounter.session.opponent.ship.ship_type!=ST_SHIP_MANTIS)) ||
                                g->encounter.session.opponent.ship.ship_type>=ST_SHIPS)) ||
       g->credits>ST_MAX_CREDITS || g->debt>ST_MAX_CREDITS)return 0;
    {uint8_t i;
     for(i=0;i<ST_SLOTS;i++){
         if(g->weapon[i]<-1 || g->weapon[i]>=(int)ST_WEAPONS ||
            g->shield[i]<-1 || g->shield[i]>=(int)ST_SHIELDS ||
            g->gadget[i]<-1 || g->gadget[i]>=(int)ST_GADGETS)return 0;
     }
    }
    /* Subtract from a bounded hold instead of adding untrusted uint16
     * quantities: e.g. 65535 + 1 would otherwise wrap to zero. A legal
     * acquisition's uint16 unit quote, including free/quest cargo, also
     * bounds historical basis; partial sales only reduce that bound.
     * This keeps future prorating and total ship worth arithmetic safe. */
    {uint8_t i,left=st_game_cargo_bays(g);
     for(i=0u;i<ST_GOODS;i++){
         uint16_t qty=g->cargo[i];
         if(qty>left || g->cost_basis[i]>(((uint32_t)qty<<16)-qty))return 0;
         left-=(uint8_t)qty;
     }
    }
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    {STAchievementState decoded;
     if(!st_ach_decode(&decoded,slot+ST_SAVE_ACH_OFFSET(0u)) ||
         (decoded.mode && decoded.mode_difficulty!=g->difficulty))return 0u;
    }
#endif
    /* Defensive normalization: never restore fuel beyond installed tanks. */
    tanks=st_game_fuel_tanks(g);
    if(g->fuel>tanks)g->fuel=tanks;
    return 1;
}
uint8_t st_save_load_slots(STGame *g,const volatile uint8_t *ram) ST_SAVE_BANKED {
    uint8_t index=newest_slot(ram,0);
    return index!=ST_SAVE_NO_SLOT && load_record(g,ram+index*ST_SAVE_SLOT_BYTES);
}
uint8_t st_save_recover_slots(STGame *g,volatile uint8_t *ram) ST_SAVE_BANKED {
    uint8_t index=newest_slot(ram,0);
    volatile uint8_t *bad;
    const volatile uint8_t *backup;
    if(index==ST_SAVE_NO_SLOT)return ST_RESTORE_FAILED;
    bad=ram+index*ST_SAVE_SLOT_BYTES;
    if(load_record(g,bad))return ST_RESTORE_OK;
    backup=ram+(uint8_t)(index^1u)*ST_SAVE_SLOT_BYTES;
    if(!st_save_slot_valid(backup,0) || !load_record(g,backup))
        return ST_RESTORE_FAILED;
    /* Only after a fully decoded backup succeeds, retire the rejected
     * record with a single-byte magic invalidation. All subsequent reads
     * and writes now use the same complete snapshot, including its trailer.
     * A power cut here either retries recovery or finds the backup directly.
     * The next write targets the rejected record, not the sole good copy. */
    bad[0]=0u;
    return ST_RESTORE_RECOVERED;
}
/* Title status and rankings must describe the same CRC-validated record.
 * Selecting that record once also avoids a second full payload checksum. */
uint8_t st_save_load_status_scores_slots(STHighScores *scores,const volatile uint8_t *ram) ST_SAVE_BANKED {
    uint8_t index=newest_slot(ram,0),i,j;
    const volatile uint8_t *src;
    memset(scores,0,sizeof(*scores));
    if(index==ST_SAVE_NO_SLOT)
        return ST_SAVE_EMPTY;
    src=ram+ST_SAVE_SCORE_OFFSET(index);
    for(i=0;i<ST_SCORE_HIGHSCORES;i++){
        STHighScore *entry=&scores->entries[i];
        uint8_t ending=src[ST_SCORE_ENDING_OFFSET],difficulty=src[ST_SCORE_DIFFICULTY_OFFSET];
        if(src[0] && ending<=ST_SCORE_MOON && difficulty<ST_DIFFICULTIES){
            for(j=0;j<ST_SCORE_MAX_NAME;j++)entry->name[j]=(char)src[j];
            entry->ending=ending;
            entry->difficulty=difficulty;
            entry->days=read16(src,ST_SCORE_DAYS_OFFSET);
            entry->worth=(int32_t)read32(src,ST_SCORE_WORTH_OFFSET);
        }
        src+=ST_SAVE_SCORE_ENTRY_BYTES;
    }
    return ram[ST_SAVE_FIELD_OFFSET(index,game_over)] ? ST_SAVE_RESULT : ST_SAVE_ACTIVE;
}
uint8_t st_save_load_scores_slots(STHighScores *scores,const volatile uint8_t *ram) ST_SAVE_BANKED {
    return st_save_load_status_scores_slots(scores,ram)!=ST_SAVE_EMPTY;
}
uint8_t st_save_load_progress_slots(STProfileProgress *progress,const volatile uint8_t *ram) ST_SAVE_BANKED {
    uint8_t index=newest_slot(ram,0),i;
    const volatile uint8_t *src;
    memset(progress,0,sizeof(*progress));
    if(index==ST_SAVE_NO_SLOT)return 0;
    src=ram+ST_SAVE_PROGRESS_OFFSET(index);
    progress->completed=read16(src,0u);
    progress->endings=src[2];
    progress->unlock_flags=src[3];
    progress->moon_victories=read16(src,4u);
    progress->legacy_count=src[6];
    if(progress->legacy_count>ST_LEGACY_ENTRIES || progress->moon_victories>progress->completed){
        memset(progress,0,sizeof(*progress));return 0;
    }
    for(i=0u;i<sizeof(progress->reserved);i++)progress->reserved[i]=src[7u+i];
    return 1;
}
uint8_t st_save_load_legacy_entry(STLegacyEntry *entry,const volatile uint8_t *ram,uint8_t position) ST_SAVE_BANKED {
    uint8_t index=newest_slot(ram,0),i,count,ship_level;
    const volatile uint8_t *src;
    memset(entry,0,sizeof(*entry));
    if(index==ST_SAVE_NO_SLOT || position>=ST_LEGACY_ENTRIES)return 0u;
    count=ram[ST_SAVE_PROGRESS_OFFSET(index)+6u];
    if(count>ST_LEGACY_ENTRIES || position>=count)return 0u;
    src=ram+ST_SAVE_LEGACY_OFFSET(index)+(uint16_t)position*ST_LEGACY_ENTRY_BYTES;
    for(i=0u;i<ST_SCORE_MAX_NAME;i++)entry->name[i]=(char)src[i];
    entry->ending=(src[20]&0x80u)?ST_SCORE_MOON:ST_SCORE_KILLED;
    entry->world=src[20]&0x7fu;
    ship_level=src[21]&63u;
    entry->difficulty=ship_level/ST_BUYABLE_SHIPS;
    entry->ship=ship_level%ST_BUYABLE_SHIPS;
    entry->standing=src[21]>>6u;
    entry->achievements=src[28];
    entry->reputation=read16(src,22u);
    entry->days=read16(src,24u);
    entry->career_sequence=read16(src,26u);
    if(!st_career_name_valid(entry->name) ||
       (entry->ending!=ST_SCORE_MOON && entry->ending!=ST_SCORE_KILLED) ||
       entry->world>=ST_SYSTEMS || entry->difficulty>=ST_DIFFICULTIES || entry->ship>=ST_BUYABLE_SHIPS ||
       entry->standing>ST_LEGACY_DEFENDER || !entry->career_sequence ||
       entry->career_sequence>read16(ram+ST_SAVE_PROGRESS_OFFSET(index),0u)){
        memset(entry,0,sizeof(*entry));return 0u;
    }
    return 1u;
}
static uint8_t completed_ending(uint8_t state){
    if(state==ST_CAREER_RETIRED)return ST_PROFILE_RETIRED;
    if(state==ST_CAREER_DEFEAT)return ST_PROFILE_DEFEAT;
    if(state==ST_CAREER_CHARTERED)return ST_PROFILE_MOON;
    return 0u;
}
/* Snapshot only proven milestones: offers, failures and pending cargo
 * do not qualify. Japori's terminal status conflates delivery and arrest;
 * artifact state also loses the outcome, so neither is recorded. */
static uint8_t legacy_achievements(const STGame *g){
    uint8_t bits=0u;
    if(g->monster_status>=2u)bits|=ST_LEGACY_MONSTER;
    if(g->dragonfly_status>=5u)bits|=ST_LEGACY_DRAGONFLY;
    if(g->scarab_status>=ST_SCARAB_KILLED)bits|=ST_LEGACY_SCARAB;
    if(g->campaign_extra.invasion==ST_INVASION_REWARD || g->campaign_extra.invasion==ST_INVASION_COMPLETE)bits|=ST_LEGACY_GEMULON;
    if(g->cargo_quests.reactor==ST_REACTOR_REWARD || g->cargo_quests.reactor==ST_REACTOR_COMPLETE)bits|=ST_LEGACY_REACTOR;
    if(g->campaign_extra.jarek==2u)bits|=ST_LEGACY_JAREK;
    if(g->wild.status==2u)bits|=ST_LEGACY_WILD;
    if(g->experiment_status==ST_EX_READY || g->experiment_status==ST_EX_USED)bits|=ST_LEGACY_EXPERIMENT;
    return bits;
}
static uint8_t legacy_standing(const STGame *g){
    if(g->police_score< -5)return ST_LEGACY_OUTLAW;
    if(g->police_score>=25 && g->reputation>=40u)return ST_LEGACY_DEFENDER;
    return ST_LEGACY_NEUTRAL;
}
static void archive_captain(volatile uint8_t *dst,const STGame *g,uint8_t ending){
    volatile uint8_t *history=dst+ST_SAVE_PROGRESS_BYTES;
    uint16_t i;
    /* Copy backwards in the destination slot; the previous slot remains
     * untouched until the entire new slot is published with its CRC. */
    for(i=ST_SAVE_LEGACY_BYTES;i>ST_LEGACY_ENTRY_BYTES;i--)
        history[i-1u]=history[i-1u-ST_LEGACY_ENTRY_BYTES];
    for(i=0u;i<ST_SCORE_MAX_NAME;i++)history[i]=(uint8_t)g->commander_name[i];
    history[20]=(uint8_t)(g->current | (ending==ST_SCORE_MOON?0x80u:0u));
    history[21]=(uint8_t)((legacy_standing(g)<<6u)|(g->difficulty*ST_BUYABLE_SHIPS+g->ship_type));
    write16(history,22u,g->reputation);
    write16(history,24u,g->days);
    write16(history,26u,read16(dst,0u));
    history[28]=legacy_achievements(g);
    if(dst[6]<ST_LEGACY_ENTRIES)dst[6]++;
}
static void write_progress(volatile uint8_t *ram,uint8_t next,uint8_t previous,const STGame *g){
    volatile uint8_t *dst=ram+ST_SAVE_PROGRESS_OFFSET(next);
    uint16_t i;
    uint8_t prior_ending=0u,ending=completed_ending(g->game_over);
    if(previous!=ST_SAVE_NO_SLOT){
        const volatile uint8_t *src=ram+ST_SAVE_PROGRESS_OFFSET(previous);
#ifdef ST_SAVE_RUN_REFERENCE
        for(i=0u;i<ST_SAVE_PROGRESS_BYTES+ST_SAVE_LEGACY_BYTES;i++)dst[i]=src[i];
#else
        copy_bytes(dst,src,ST_SAVE_PROGRESS_BYTES+ST_SAVE_LEGACY_BYTES);
#endif
        prior_ending=completed_ending(ram[ST_SAVE_FIELD_OFFSET(previous,game_over)]);
    }else{
        for(i=0u;i<ST_SAVE_PROGRESS_BYTES+ST_SAVE_LEGACY_BYTES;i++)dst[i]=0u;
    }
    /* A final result is counted on its first committed save, regardless of
     * ranking. Re-saving the result is idempotent; pending defeat isn't final. */
    if(ending && !prior_ending){
        uint16_t count=read16(dst,0u);
        if(count!=65535u)write16(dst,0u,(uint16_t)(count+1u));
        dst[2]|=ending;
        /* Legacy story history is not a high-score table. Retirement and
         * abandoned careers never append entries or earn NG+ experience.
         * Require a real claimed moon, not the old charter-only fixture. */
        if(ending==ST_PROFILE_MOON && g->campaign.moon_bought && g->current==ST_EVENT_UTOPIA){
            uint16_t wins=read16(dst,4u);
            if(wins!=UINT16_MAX)write16(dst,4u,(uint16_t)(wins+1u));
            archive_captain(dst,g,ST_SCORE_MOON);
        }else if(ending==ST_PROFILE_DEFEAT){
            archive_captain(dst,g,ST_SCORE_KILLED);
        }
    }
}
static void write_scores(volatile uint8_t *dst,const STHighScores *scores){
    uint8_t i,j;
    for(i=0;i<ST_SCORE_HIGHSCORES;i++){
        const STHighScore *entry=&scores->entries[i];
        for(j=0;j<ST_SCORE_MAX_NAME;j++)dst[j]=(uint8_t)entry->name[j];
        dst[ST_SCORE_MAX_NAME]=0;
        dst[ST_SCORE_ENDING_OFFSET]=entry->ending;
        dst[ST_SCORE_DIFFICULTY_OFFSET]=entry->difficulty;
        write16(dst,ST_SCORE_DAYS_OFFSET,entry->days);
        write32(dst,ST_SCORE_WORTH_OFFSET,(uint32_t)entry->worth);
        dst+=ST_SAVE_SCORE_ENTRY_BYTES;
    }
}
#ifdef ST_ACHIEVEMENT_SAVE_LAB

/* Private, offline migration rehearsal. Old and new raw game payloads use
 * the SAME host ABI. A real SDCC image is not supported by this function.
 * Never write the input image, never infer missing action history, and
 * never run the usual result-counting save path during conversion. */
#define ST_NATIVE_V17_STRIDE (ST_SAVE_SLOT_BYTES-ST_SAVE_ACH_BYTES)
#define ST_NATIVE_V17_PAYLOAD (ST_SAVE_PAYLOAD_BYTES-ST_SAVE_ACH_BYTES)
static uint8_t native_v17_valid(const uint8_t *src){
    uint16_t crc;
    if(src[0]!='S' || src[1]!='T' || src[2]!='G' || src[3]!='1' ||
       read16(src,4u)!=17u || read16(src,6u)!=ST_NATIVE_V17_PAYLOAD)return 0u;
    crc=crc_block(src+4u,8u,0xffffu);
    return crc_block(src+ST_SAVE_HEADER_BYTES,ST_NATIVE_V17_PAYLOAD,crc)==read16(src,12u);
}
static void imported_flag(uint8_t *mask,unsigned id){
    mask[id>>3u]|=(uint8_t)(1u<<(id&7u));
}
static void imported_fact(STAchievementState *state,uint8_t *facts,unsigned id){
    imported_flag(state->profile,id);
    if(facts && st_ach_catalog[id].story)imported_flag(facts,id);
}
static void imported_quests(STAchievementState *state,uint8_t *facts,uint8_t legacy){
    static const uint8_t ids[8]={ST_ACH_MONSTER,ST_ACH_DRAGONFLY,ST_ACH_SCARAB,
        ST_ACH_GEMULON,ST_ACH_REACTOR,ST_ACH_JAREK,ST_ACH_WILD,ST_ACH_EXPERIMENT};
    unsigned i;
    for(i=0u;i<8u;i++)if(legacy&(1u<<i))imported_fact(state,facts,ids[i]);
}
static uint8_t migrate_native_record(const uint8_t *old,uint8_t *dst){
    uint8_t scratch[ST_SAVE_RAM_BANK_BYTES]={0};
    uint8_t stories[ST_LEGACY_ENTRIES*2u*ST_ACH_MASK_BYTES]={0};
    STGame g;
    STProfileProgress progress;
    STAchievementState state={0};
    unsigned i;
    if(!native_v17_valid(old))return 0u;
    /* Construct one isolated new-format record, with valid empty evidence,
     * so the ordinary semantic decoder and trailer readers can validate it. */
    memcpy(scratch,old,ST_NATIVE_V17_STRIDE);
    write16(scratch,4u,ST_SAVE_VERSION);
    write16(scratch,6u,(uint16_t)ST_SAVE_PAYLOAD_BYTES);
    write16(scratch,12u,slot_checksum(scratch));
    if(!load_record(&g,scratch) || !st_save_load_progress_slots(&progress,scratch) ||
       progress.legacy_count>progress.completed ||
       (progress.moon_victories && !(progress.endings&ST_PROFILE_MOON)))return 0u;
    state.history_incomplete=1u;
    if(progress.moon_victories)imported_flag(state.profile,ST_ACH_FIRST_MOON);
    if(st_ach_max_budget(progress.moon_victories)==25u)imported_flag(state.profile,ST_ACH_LEGEND);
    for(i=0u;i<progress.legacy_count;i++){
        STLegacyEntry entry;
        /* Keep scratch CRC-valid for every checked legacy-entry read.
         * Publish the separately staged story facts only after validation. */
        uint8_t *facts=stories+i*2u*ST_ACH_MASK_BYTES;
        if(!st_save_load_legacy_entry(&entry,scratch,(uint8_t)i))return 0u;
        imported_quests(&state,facts,entry.achievements);
        if(entry.ending==ST_SCORE_MOON){
            if(!progress.moon_victories || entry.world!=ST_EVENT_UTOPIA)return 0u;
            imported_fact(&state,facts,ST_ACH_FIRST_MOON);
            imported_fact(&state,facts,ST_ACH_MOON_BEGINNER+entry.difficulty);
            if(entry.days<=ST_ACH_MOONSHOT_DAYS)imported_fact(&state,facts,ST_ACH_QUICK_MOON);
        }
    }
    /* Current captain's provable quest facts are separate from archive
     * names and lifetime unlocks. Do not invent retrospective firsts. */
    imported_quests(&state,state.career,legacy_achievements(&g));
    if(g.game_over==ST_CAREER_CHARTERED && g.campaign.moon_bought &&
       g.current==ST_EVENT_UTOPIA && progress.moon_victories){
        imported_flag(state.career,ST_ACH_FIRST_MOON);
        imported_flag(state.career,ST_ACH_MOON_BEGINNER+g.difficulty);
        imported_flag(state.profile,ST_ACH_FIRST_MOON);
        imported_flag(state.profile,ST_ACH_MOON_BEGINNER+g.difficulty);
        if(g.days<=ST_ACH_MOONSHOT_DAYS){
            imported_flag(state.career,ST_ACH_QUICK_MOON);
            imported_flag(state.profile,ST_ACH_QUICK_MOON);
        }
    }
    for(i=ST_ACH_MOON_BEGINNER;i<=ST_ACH_MOON_IMPOSSIBLE;i++)
        if(!st_ach_has(state.profile,i))break;
    if(i>ST_ACH_MOON_IMPOSSIBLE)imported_flag(state.profile,ST_ACH_ALL_DIFFICULTIES);
    memcpy(state.acknowledged,state.profile,ST_ACH_MASK_BYTES);
    if(!st_ach_state_valid(&state))return 0u;
    st_ach_encode(scratch+ST_SAVE_ACH_OFFSET(0u),&state);
    memcpy(scratch+ST_SAVE_ACH_OFFSET(0u)+ST_ACH_STATE_BYTES,stories,sizeof(stories));
    write16(scratch,12u,slot_checksum(scratch));
    if(!st_save_slot_valid(scratch,0) || !load_record(&g,scratch))return 0u;
    memcpy(dst,scratch,ST_SAVE_SLOT_BYTES);
    return 1u;
}
uint8_t st_save_import_native_v17_image(const uint8_t *source,size_t source_bytes,
                                        uint8_t *destination,size_t destination_bytes){
    uint8_t staged[ST_SAVE_RAM_BYTES]={0};
    unsigned bank,i;
    uintptr_t a=(uintptr_t)source,b=(uintptr_t)destination;
    if(!source || !destination || source_bytes!=ST_SAVE_RAM_BYTES || destination_bytes!=ST_SAVE_RAM_BYTES ||
       (a<=b?b-a:a-b)<ST_SAVE_RAM_BYTES)return 0u;
    for(bank=0u;bank<ST_SAVE_RAM_BANKS;bank++){
        const uint8_t *src=source+bank*ST_SAVE_RAM_BANK_BYTES;
        uint8_t *dst=staged+bank*ST_SAVE_RAM_BANK_BYTES;
        uint8_t valid0=migrate_native_record(src,dst);
        uint8_t valid1=migrate_native_record(src+ST_NATIVE_V17_STRIDE,dst+ST_SAVE_SLOT_BYTES);
        if(!valid0 && !valid1){
            /* Empty/erased bank is allowed. Unknown or unreadable nonempty
             * bank aborts the entire import instead of deleting a career. */
            for(i=0u;i<ST_SAVE_RAM_BANK_BYTES-2u;i++)
                if(src[i]!=0u && src[i]!=0xffu)return 0u;
            memcpy(dst,src,ST_SAVE_RAM_BANK_BYTES);
            continue;
        }
        if(!valid0)memcpy(dst,dst+ST_SAVE_SLOT_BYTES,ST_SAVE_SLOT_BYTES);
        if(!valid1)memcpy(dst+ST_SAVE_SLOT_BYTES,dst,ST_SAVE_SLOT_BYTES);
        /* Preserve the exact sequence numbers and both independently valid
         * snapshots. If one was invalid, duplicate the good snapshot. */
        memcpy(dst+ST_SAVE_RAM_BANK_BYTES-2u,src+ST_SAVE_RAM_BANK_BYTES-2u,2u);
    }
    memcpy(destination,staged,sizeof(staged));
    return 1u;
}

uint8_t st_save_load_achievements(STAchievementState *out,const volatile uint8_t *ram){
    uint8_t index=newest_slot(ram,0);
    memset(out,0,sizeof(*out));
    return index!=ST_SAVE_NO_SLOT && st_ach_decode(out,ram+ST_SAVE_ACH_OFFSET(index));
}
uint8_t st_save_load_achievement_story(STAchievementStory *out,const volatile uint8_t *ram,uint8_t position){
    STLegacyEntry entry;
    uint8_t index=newest_slot(ram,0),i;
    const volatile uint8_t *src;
    memset(out,0,sizeof(*out));
    if(index==ST_SAVE_NO_SLOT || !st_save_load_legacy_entry(&entry,ram,position))return 0u;
    src=ram+ST_SAVE_ACH_OFFSET(index)+ST_ACH_STATE_BYTES+(uint16_t)position*2u*ST_ACH_MASK_BYTES;
    strcpy(out->name,entry.name);
    out->ending=entry.ending==ST_SCORE_MOON?ST_CAREER_CHARTERED:ST_CAREER_DEFEAT;
    for(i=0u;i<ST_ACH_MASK_BYTES;i++){
        out->facts[i]=src[i];out->new_facts[i]=src[ST_ACH_MASK_BYTES+i];
    }
    if(!st_ach_story_valid(out)){memset(out,0,sizeof(*out));return 0u;}
    return 1u;
}
static void write_achievement(volatile uint8_t *ram,uint8_t next,uint8_t previous,const STGame *g,
                              const STAchievementState *achievement){
    volatile uint8_t *dst=ram+ST_SAVE_ACH_OFFSET(next);
    volatile uint8_t *history=dst+ST_ACH_STATE_BYTES;
    uint16_t i;
    uint8_t prior_ending=0u;
    st_ach_encode(dst,achievement);
    if(previous!=ST_SAVE_NO_SLOT){
        const volatile uint8_t *src=ram+ST_SAVE_ACH_OFFSET(previous)+ST_ACH_STATE_BYTES;
        for(i=0u;i<ST_LEGACY_ENTRIES*2u*ST_ACH_MASK_BYTES;i++)history[i]=src[i];
        prior_ending=completed_ending(ram[ST_SAVE_FIELD_OFFSET(previous,game_over)]);
    }else{
        for(i=0u;i<ST_LEGACY_ENTRIES*2u*ST_ACH_MASK_BYTES;i++)history[i]=0u;
    }
    /* Rotate exactly when write_progress archives a captain, never on a
     * repeated result save or retirement. Names remain in the existing
     * parallel legacy entry, so no new identifier or duplicated name. */
    if(!prior_ending && (g->game_over==ST_CAREER_DEFEAT ||
        (g->game_over==ST_CAREER_CHARTERED && g->campaign.moon_bought && g->current==ST_EVENT_UTOPIA))){
        STAchievementStory story;
        st_ach_story(achievement,g,&story);
        for(i=ST_LEGACY_ENTRIES*2u*ST_ACH_MASK_BYTES;i>2u*ST_ACH_MASK_BYTES;i--)
            history[i-1u]=history[i-1u-2u*ST_ACH_MASK_BYTES];
        for(i=0u;i<ST_ACH_MASK_BYTES;i++){
            history[i]=story.facts[i];history[ST_ACH_MASK_BYTES+i]=story.new_facts[i];
        }
    }
}
void st_save_store_achievement_slots(volatile uint8_t *ram,const STGame *g,
                                    const STHighScores *scores,STAchievementState *achievement){
#else
void st_save_store_profile_slots(volatile uint8_t *ram,const STGame *g,
                                 const STHighScores *scores) ST_SAVE_BANKED {
#endif
    uint32_t last=0;
    uint8_t previous=newest_slot(ram,&last);
    uint8_t next=previous==0u?1u:0u;
    volatile uint8_t *slot=ram+next*ST_SAVE_SLOT_BYTES;
    volatile uint8_t *trailer=ram+ST_SAVE_SCORE_OFFSET(next);
    uint16_t i;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    STAchievementState staged;
    /* Refuse bad evidence before invalidating even the older copy. */
    if(!achievement || !st_ach_state_valid(achievement) ||
       (achievement->mode && achievement->mode_difficulty!=g->difficulty))return;
#endif
    /* Publish the entire game, rankings and permanent progress with one commit marker. */
    for(i=0;i<4u;i++)slot[i]=0;
    if(!write_game(slot+ST_SAVE_HEADER_BYTES,g))return;
    if(scores)write_scores(trailer,scores);
    else if(previous!=ST_SAVE_NO_SLOT){
        const volatile uint8_t *prev_trailer=ram+ST_SAVE_SCORE_OFFSET(previous);
        copy_bytes(trailer,prev_trailer,ST_SAVE_SCORE_BYTES);
    }else{
        for(i=0;i<ST_SAVE_SCORE_BYTES;i++)trailer[i]=0;
    }
    write_progress(ram,next,previous,g);
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    /* Derive the lifetime award from the same progress bytes being sealed,
     * not from a moon purchase, repeated observation, or archive length. */
    staged=*achievement;
    st_ach_sync_progress(&staged,read16(ram+ST_SAVE_PROGRESS_OFFSET(next),4u));
    write_achievement(ram,next,previous,g,&staged);
#endif
    write16(slot,4u,ST_SAVE_VERSION);
    write16(slot,6u,(uint16_t)ST_SAVE_PAYLOAD_BYTES);
    write32(slot,8u,last+1u);
    write16(slot,12u,slot_checksum(slot));
    slot[0]='S';slot[1]='T';slot[2]='G';slot[3]='1';
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    *achievement=staged;
#endif
}
#ifndef ST_ACHIEVEMENT_SAVE_LAB
void st_save_store_slots(volatile uint8_t *ram,const STGame *g) ST_SAVE_BANKED {
    st_save_store_profile_slots(ram,g,0);
}
#endif
