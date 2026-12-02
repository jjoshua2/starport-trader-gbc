/* Standalone CGB memory capability diagnostic. Never link into the game.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdint.h>
#include <stdio.h>

uint16_t st_probe_rom16(void) __banked;
uint16_t st_probe_rom31(void) __banked;

/* Foreground only, interrupts enabled on entry. The GBDK stack resides
 * in the switchable WRAM window. After DI there must be no CALL, PUSH,
 * POP, stack-local read/write, or RET until the original SVBK is restored.
 * This destructive probe uses only spare WRAM banks 2..7 on a standalone
 * diagnostic ROM; it never enables or writes cartridge SRAM.
 * The pattern differs by bank AND address, so aliasing is detected.
 */
static uint8_t probe_wram(void) __sdcccall(1) __naked {
    __asm
        di
        ldh a,(#0x70)
        and #7
        ld c,a
        ld b,#2
010$:
        ld a,b
        ldh (#0x70),a
        ld hl,#0xd000
011$:
        ld a,h
        xor l
        xor b
        ld (hl+),a
        ld a,h
        cp #0xe0
        jr nz,011$
        inc b
        ld a,b
        cp #8
        jr nz,010$
        ld b,#2
020$:
        ld a,b
        ldh (#0x70),a
        ld hl,#0xd000
021$:
        ld a,h
        xor l
        xor b
        cp (hl)
        jr nz,099$
        inc hl
        ld a,h
        cp #0xe0
        jr nz,021$
        inc b
        ld a,b
        cp #8
        jr nz,020$
        ld b,#1
        jr 100$
099$:
        ld b,#0
100$:
        ld a,c
        ldh (#0x70),a
        ld a,b
        ei
        ret
    __endasm;
}

#define ST_WRAM_COPY_BANK 2
#define ST_WRAM_COPY_CHUNK probe_copy_2
#include "../src/wram_copy.h"

#define ST_WRAM_COPY_BANK 3
#define ST_WRAM_COPY_CHUNK probe_copy_3
#include "../src/wram_copy.h"

#define ST_WRAM_COPY_BANK 4
#define ST_WRAM_COPY_BATCH4
#define ST_WRAM_COPY_CHUNK probe_copy_4
#include "../src/wram_copy.h"

#define ST_WRAM_COPY_BANK 5
#define ST_WRAM_COPY_CHUNK probe_copy_5
#include "../src/wram_copy.h"

#define ST_WRAM_COPY_BANK 6
#define ST_WRAM_COPY_CHUNK probe_copy_6
#include "../src/wram_copy.h"

#define ST_WRAM_COPY_BANK 7
#define ST_WRAM_COPY_CHUNK probe_copy_7
#include "../src/wram_copy.h"

/* Exercise the real shared kernel, not another implementation of bank
 * switching. Fixed ordinary globals and a stack buffer exercise both
 * copy paths. All spare banks have distinct data and untouched guards. */
static uint8_t fixed_buffer[128];
static void transfer(uint8_t bank,uint8_t *live,uint16_t offset,uint16_t n,uint16_t restore){
    uint8_t *spare=(uint8_t *)(0xd000u+offset);
    switch(bank){
        case 2u:probe_copy_2(live,spare,n,restore);break;
        case 3u:probe_copy_3(live,spare,n,restore);break;
        case 4u:probe_copy_4(live,spare,n,restore);break;
        case 5u:probe_copy_5(live,spare,n,restore);break;
        case 6u:probe_copy_6(live,spare,n,restore);break;
        case 7u:probe_copy_7(live,spare,n,restore);break;
    }
}
static uint8_t fixed_pattern(uint8_t bank,uint8_t i){
    return (uint8_t)(bank*29u+i*7u+0x31u);
}
static uint8_t stack_pattern(uint8_t bank,uint8_t i){
    return (uint8_t)(bank*47u+i*11u+0x62u);
}
static uint8_t probe_shared_copy(void){
    uint8_t stack_buffer[128],bank,i;
    uint16_t fixed=(uint16_t)fixed_buffer,stack=(uint16_t)stack_buffer;
    if(fixed<0xc000u || fixed>0xcf80u || stack<0xd000u || stack>0xdf80u)
        return 0u;
    SVBK_REG=1u; /* selector zero aliases the same live stack bank */
    for(bank=2u;bank<=7u;bank++){
        for(i=0u;i<128u;i++){
            fixed_buffer[i]=fixed_pattern(bank,i);
            stack_buffer[i]=stack_pattern(bank,i);
        }
        transfer(bank,fixed_buffer,0x100u,128u,0u);
        transfer(bank,stack_buffer,0xf80u,128u,0u);
        transfer(bank,fixed_buffer,0u,1u,0u);
        if((SVBK_REG&7u)!=1u)return 0u;
        for(i=0u;i<128u;i++){
            if(fixed_buffer[i]!=fixed_pattern(bank,i) ||
               stack_buffer[i]!=stack_pattern(bank,i))return 0u;
            fixed_buffer[i]=0u;stack_buffer[i]=0u;
        }
        transfer(bank,fixed_buffer,0u,1u,1u);
        if(fixed_buffer[0]!=fixed_pattern(bank,0u) || fixed_buffer[1])return 0u;
        transfer(bank,fixed_buffer,0x100u,128u,1u);
        transfer(bank,stack_buffer,0xf80u,128u,1u);
        if((SVBK_REG&7u)!=1u)return 0u;
        for(i=0u;i<128u;i++)
            if(fixed_buffer[i]!=fixed_pattern(bank,i) ||
               stack_buffer[i]!=stack_pattern(bank,i))return 0u;
        wait_vbl_done();
    }
    return 1u;
}

/* Test every chunk length, unaligned live/WRAM addresses, and both
 * directions; independent bank and stack sentinels are checked in PyBoy. */
static uint8_t probe_bank4_chunks(void){
    uint8_t stack[130],n,i;
    for(n=1u;n<=128u;n++){
        for(i=0u;i<130u;i++)stack[i]=(uint8_t)(n+3u*i);
        probe_copy_4(stack+1u,(uint8_t *)0xd201u,n,0u);
        for(i=0u;i<130u;i++)
            if(stack[i]!=(uint8_t)(n+3u*i))return 0u;
        for(i=1u;i<=n;i++)stack[i]=0x5au;
        probe_copy_4(stack+1u,(uint8_t *)0xd201u,n,1u);
        for(i=0u;i<130u;i++)
            if(stack[i]!=(uint8_t)(n+3u*i))return 0u;
        if((SVBK_REG&7u)!=1u)return 0u;
    }
    return 1u;
}

void main(void){
    uint8_t i,ok,original;
    volatile uint8_t *guard=(volatile uint8_t *)0xd200u;
    DISPLAY_ON;
    printf("CGB MEMORY PROBE\n");
    if(_cpu!=CGB_TYPE){
        printf("CGB REQUIRED\n");
        for(;;)wait_vbl_done();
    }
    /* Bank 0/1 are aliases in the switchable window. The standalone
     * diagnostic uses bank 1, and reserves this small sentinel away
     * from its stack and static data. */
    original=SVBK_REG&7u;
    if(original>1u){
        printf("UNEXPECTED WRAM BANK\n");
        for(;;)wait_vbl_done();
    }
    for(i=0;i<16u;i++)guard[i]=(uint8_t)(0xa0u+i);
    ok=probe_wram();
    if((SVBK_REG&7u)!=original)ok=0;
    for(i=0;i<16u;i++)if(guard[i]!=(uint8_t)(0xa0u+i))ok=0;
    printf("WRAM 2-7: %s\n",ok?"PASS":"FAIL");
    ok=probe_shared_copy();
    for(i=0;i<16u;i++)if(guard[i]!=(uint8_t)(0xa0u+i))ok=0;
    printf("COPY 2-7: %s\n",ok?"PASS":"FAIL");
    printf("CHUNKS 1-128: %s\n",probe_bank4_chunks()?"PASS":"FAIL");
    /* Call actual code linked above the existing 256 KiB boundary. */
    ok=(st_probe_rom16()==0x16a5u && st_probe_rom31()==0x31b7u);
    printf("ROM 16,31: %s\n",ok?"PASS":"FAIL");
    printf("NO SRAM WRITES\n");
    for(;;)wait_vbl_done();
}
