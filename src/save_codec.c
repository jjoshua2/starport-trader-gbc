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
 * of i. Low bytes first, high bytes exactly 256 bytes later. This layout
 * needs no linker alignment and stays entirely in bank 7.
 * Generated as mix=i^(i>>4), word=(mix<<12)^(mix<<5)^mix.
 */
static uint16_t crc_step(uint16_t crc,uint8_t byte){
    uint8_t mix=(uint8_t)((crc>>8)^byte);
    mix^=(uint8_t)(mix>>4);
    return (uint16_t)((crc<<8)^((uint16_t)mix<<12)^((uint16_t)mix<<5)^mix);
}
#ifdef __SDCC
const uint8_t st_crc16_lookup[512]={
    0x00u,0x21u,0x42u,0x63u,0x84u,0xa5u,0xc6u,0xe7u,0x08u,0x29u,0x4au,0x6bu,0x8cu,0xadu,0xceu,0xefu,
    0x31u,0x10u,0x73u,0x52u,0xb5u,0x94u,0xf7u,0xd6u,0x39u,0x18u,0x7bu,0x5au,0xbdu,0x9cu,0xffu,0xdeu,
    0x62u,0x43u,0x20u,0x01u,0xe6u,0xc7u,0xa4u,0x85u,0x6au,0x4bu,0x28u,0x09u,0xeeu,0xcfu,0xacu,0x8du,
    0x53u,0x72u,0x11u,0x30u,0xd7u,0xf6u,0x95u,0xb4u,0x5bu,0x7au,0x19u,0x38u,0xdfu,0xfeu,0x9du,0xbcu,
    0xc4u,0xe5u,0x86u,0xa7u,0x40u,0x61u,0x02u,0x23u,0xccu,0xedu,0x8eu,0xafu,0x48u,0x69u,0x0au,0x2bu,
    0xf5u,0xd4u,0xb7u,0x96u,0x71u,0x50u,0x33u,0x12u,0xfdu,0xdcu,0xbfu,0x9eu,0x79u,0x58u,0x3bu,0x1au,
    0xa6u,0x87u,0xe4u,0xc5u,0x22u,0x03u,0x60u,0x41u,0xaeu,0x8fu,0xecu,0xcdu,0x2au,0x0bu,0x68u,0x49u,
    0x97u,0xb6u,0xd5u,0xf4u,0x13u,0x32u,0x51u,0x70u,0x9fu,0xbeu,0xddu,0xfcu,0x1bu,0x3au,0x59u,0x78u,
    0x88u,0xa9u,0xcau,0xebu,0x0cu,0x2du,0x4eu,0x6fu,0x80u,0xa1u,0xc2u,0xe3u,0x04u,0x25u,0x46u,0x67u,
    0xb9u,0x98u,0xfbu,0xdau,0x3du,0x1cu,0x7fu,0x5eu,0xb1u,0x90u,0xf3u,0xd2u,0x35u,0x14u,0x77u,0x56u,
    0xeau,0xcbu,0xa8u,0x89u,0x6eu,0x4fu,0x2cu,0x0du,0xe2u,0xc3u,0xa0u,0x81u,0x66u,0x47u,0x24u,0x05u,
    0xdbu,0xfau,0x99u,0xb8u,0x5fu,0x7eu,0x1du,0x3cu,0xd3u,0xf2u,0x91u,0xb0u,0x57u,0x76u,0x15u,0x34u,
    0x4cu,0x6du,0x0eu,0x2fu,0xc8u,0xe9u,0x8au,0xabu,0x44u,0x65u,0x06u,0x27u,0xc0u,0xe1u,0x82u,0xa3u,
    0x7du,0x5cu,0x3fu,0x1eu,0xf9u,0xd8u,0xbbu,0x9au,0x75u,0x54u,0x37u,0x16u,0xf1u,0xd0u,0xb3u,0x92u,
    0x2eu,0x0fu,0x6cu,0x4du,0xaau,0x8bu,0xe8u,0xc9u,0x26u,0x07u,0x64u,0x45u,0xa2u,0x83u,0xe0u,0xc1u,
    0x1fu,0x3eu,0x5du,0x7cu,0x9bu,0xbau,0xd9u,0xf8u,0x17u,0x36u,0x55u,0x74u,0x93u,0xb2u,0xd1u,0xf0u,
    0x00u,0x10u,0x20u,0x30u,0x40u,0x50u,0x60u,0x70u,0x81u,0x91u,0xa1u,0xb1u,0xc1u,0xd1u,0xe1u,0xf1u,
    0x12u,0x02u,0x32u,0x22u,0x52u,0x42u,0x72u,0x62u,0x93u,0x83u,0xb3u,0xa3u,0xd3u,0xc3u,0xf3u,0xe3u,
    0x24u,0x34u,0x04u,0x14u,0x64u,0x74u,0x44u,0x54u,0xa5u,0xb5u,0x85u,0x95u,0xe5u,0xf5u,0xc5u,0xd5u,
    0x36u,0x26u,0x16u,0x06u,0x76u,0x66u,0x56u,0x46u,0xb7u,0xa7u,0x97u,0x87u,0xf7u,0xe7u,0xd7u,0xc7u,
    0x48u,0x58u,0x68u,0x78u,0x08u,0x18u,0x28u,0x38u,0xc9u,0xd9u,0xe9u,0xf9u,0x89u,0x99u,0xa9u,0xb9u,
    0x5au,0x4au,0x7au,0x6au,0x1au,0x0au,0x3au,0x2au,0xdbu,0xcbu,0xfbu,0xebu,0x9bu,0x8bu,0xbbu,0xabu,
    0x6cu,0x7cu,0x4cu,0x5cu,0x2cu,0x3cu,0x0cu,0x1cu,0xedu,0xfdu,0xcdu,0xddu,0xadu,0xbdu,0x8du,0x9du,
    0x7eu,0x6eu,0x5eu,0x4eu,0x3eu,0x2eu,0x1eu,0x0eu,0xffu,0xefu,0xdfu,0xcfu,0xbfu,0xafu,0x9fu,0x8fu,
    0x91u,0x81u,0xb1u,0xa1u,0xd1u,0xc1u,0xf1u,0xe1u,0x10u,0x00u,0x30u,0x20u,0x50u,0x40u,0x70u,0x60u,
    0x83u,0x93u,0xa3u,0xb3u,0xc3u,0xd3u,0xe3u,0xf3u,0x02u,0x12u,0x22u,0x32u,0x42u,0x52u,0x62u,0x72u,
    0xb5u,0xa5u,0x95u,0x85u,0xf5u,0xe5u,0xd5u,0xc5u,0x34u,0x24u,0x14u,0x04u,0x74u,0x64u,0x54u,0x44u,
    0xa7u,0xb7u,0x87u,0x97u,0xe7u,0xf7u,0xc7u,0xd7u,0x26u,0x36u,0x06u,0x16u,0x66u,0x76u,0x46u,0x56u,
    0xd9u,0xc9u,0xf9u,0xe9u,0x99u,0x89u,0xb9u,0xa9u,0x58u,0x48u,0x78u,0x68u,0x18u,0x08u,0x38u,0x28u,
    0xcbu,0xdbu,0xebu,0xfbu,0x8bu,0x9bu,0xabu,0xbbu,0x4au,0x5au,0x6au,0x7au,0x0au,0x1au,0x2au,0x3au,
    0xfdu,0xedu,0xddu,0xcdu,0xbdu,0xadu,0x9du,0x8du,0x7cu,0x6cu,0x5cu,0x4cu,0x3cu,0x2cu,0x1cu,0x0cu,
    0xefu,0xffu,0xcfu,0xdfu,0xafu,0xbfu,0x8fu,0x9fu,0x6eu,0x7eu,0x4eu,0x5eu,0x2eu,0x3eu,0x0eu,0x1eu,
};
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
        ld c,b
        ld b,a
        ld a,(hl+)
        xor b
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,102$
        inc d
102$:
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,b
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
        ld c,b
        ld b,a
        ld a,(hl+)
        xor b
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,104$
        inc d
104$:
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,b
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
        ld c,b
        ld b,a
        ld a,(hl+)
        xor b
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,106$
        inc d
106$:
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,b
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
        ld c,b
        ld b,a
        ld a,(hl+)
        xor b
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,108$
        inc d
108$:
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,b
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
        ld c,b
        ld b,a
        ld a,(hl+)
        xor b
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,110$
        inc d
110$:
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,b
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
        ld c,b
        ld b,a
        ld a,(hl+)
        xor b
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,112$
        inc d
112$:
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,b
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
        ld c,b
        ld b,a
        ld a,(hl+)
        xor b
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,114$
        inc d
114$:
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,b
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
        ld c,b
        ld b,a
        ld a,(hl+)
        xor b
        ld de,#_st_crc16_lookup
        add a,e
        ld e,a
        jr nc,116$
        inc d
116$:
        ld a,(de)
        ld b,a
        inc d
        ld a,(de)
        xor c
        ld c,b
        ld b,a
        ; Update the 16-bit group counter on stack, preserving input and CRC.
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
    offset=(uint16_t)(index*ST_SAVE_SLOT_BYTES+ST_SAVE_HEADER_BYTES+offsetof(STGame,game_over));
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
uint8_t st_save_load_slots(STGame *g,const volatile uint8_t *ram) ST_SAVE_BANKED {
    uint8_t index=newest_slot(ram,0),tanks;
    const volatile uint8_t *slot;
    uint8_t *dst=(uint8_t*)g;
    if(index==ST_SAVE_NO_SLOT)return 0;
    slot=ram+index*ST_SAVE_SLOT_BYTES;
    copy_bytes(dst,slot+ST_SAVE_HEADER_BYTES,ST_SAVE_GAME_BYTES);
    if(g->criminal_quote_bits>>ST_GOODS || (g->preferences&~ST_PREF_MASK))return 0;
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
       g->encounter.ticks_left>ST_ROUTE_ROLLS || g->encounter.inspected>1u || g->encounter.arrival_pending>1u ||
       g->encounter.session.police_pass>1u || g->encounter.session.opponent_surrendered>1u ||
       (g->encounter.session.opponent_surrendered && !g->encounter.session.opponent_fleeing) ||
       (g->encounter.orbit_offer!=ST_ENC_ACTION_IGNORE && g->encounter.orbit_offer!=ST_ENC_ACTION_BUY &&
        g->encounter.orbit_offer!=ST_ENC_ACTION_SELL) ||
       (g->encounter.active && g->encounter.session.phase>ST_ENC_BOARDING) ||
       (g->encounter.active && g->encounter.session.phase==ST_ENC_BOARDING &&
        g->encounter.kind!=ST_ENC_PIRATE && g->encounter.kind!=ST_ENC_TRADER) ||
       (g->encounter.active && (g->encounter.kind<ST_ENC_PIRATE ||
                                g->encounter.kind>ST_ENC_CUSTOMS ||
                                (g->encounter.kind==ST_ENC_MANTIS &&
                                 (g->encounter.session.opponent.kind!=ST_ENC_MANTIS ||
                                  g->encounter.session.opponent.ship.ship_type!=ST_SHIP_MANTIS)) ||
                                g->encounter.session.opponent.ship.ship_type>=ST_SHIPS)) ||
       g->credits>ST_MAX_CREDITS || g->debt>ST_MAX_CREDITS ||
       st_game_hold(g)>st_game_cargo_bays(g))return 0;
    {uint8_t i;
     for(i=0;i<ST_SLOTS;i++){
         if(g->weapon[i]<-1 || g->weapon[i]>=(int)ST_WEAPONS ||
            g->shield[i]<-1 || g->shield[i]>=(int)ST_SHIELDS ||
            g->gadget[i]<-1 || g->gadget[i]>=(int)ST_GADGETS)return 0;
     }
    }
    /* Defensive normalization: never restore fuel beyond installed tanks. */
    tanks=st_game_fuel_tanks(g);
    if(g->fuel>tanks)g->fuel=tanks;
    return 1;
}
uint8_t st_save_load_scores_slots(STHighScores *scores,const volatile uint8_t *ram) ST_SAVE_BANKED {
    uint8_t index=newest_slot(ram,0),i,j;
    const volatile uint8_t *src;
    memset(scores,0,sizeof(*scores));
    if(index==ST_SAVE_NO_SLOT)
        return 0;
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
    return 1;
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
        for(i=0u;i<ST_SAVE_PROGRESS_BYTES+ST_SAVE_LEGACY_BYTES;i++)dst[i]=src[i];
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
void st_save_store_profile_slots(volatile uint8_t *ram,const STGame *g,
                                 const STHighScores *scores) ST_SAVE_BANKED {
    uint32_t last=0;
    uint8_t previous=newest_slot(ram,&last);
    uint8_t next=previous==0u?1u:0u;
    const uint8_t *src=(const uint8_t*)g;
    volatile uint8_t *slot=ram+next*ST_SAVE_SLOT_BYTES;
    volatile uint8_t *trailer=ram+ST_SAVE_SCORE_OFFSET(next);
    uint16_t i;
    /* Publish the entire game, rankings and permanent progress with one commit marker. */
    for(i=0;i<4u;i++)slot[i]=0;
    copy_bytes(slot+ST_SAVE_HEADER_BYTES,src,ST_SAVE_GAME_BYTES);
    if(scores)write_scores(trailer,scores);
    else if(previous!=ST_SAVE_NO_SLOT){
        const volatile uint8_t *prev_trailer=ram+ST_SAVE_SCORE_OFFSET(previous);
        copy_bytes(trailer,prev_trailer,ST_SAVE_SCORE_BYTES);
    }else{
        for(i=0;i<ST_SAVE_SCORE_BYTES;i++)trailer[i]=0;
    }
    write_progress(ram,next,previous,g);
    write16(slot,4u,ST_SAVE_VERSION);
    write16(slot,6u,(uint16_t)ST_SAVE_PAYLOAD_BYTES);
    write32(slot,8u,last+1u);
    write16(slot,12u,slot_checksum(slot));
    slot[0]='S';slot[1]='T';slot[2]='G';slot[3]='1';
}
void st_save_store_slots(volatile uint8_t *ram,const STGame *g) ST_SAVE_BANKED {
    st_save_store_profile_slots(ram,g,0);
}
