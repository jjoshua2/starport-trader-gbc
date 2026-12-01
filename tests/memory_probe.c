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
    /* Call actual code linked above the existing 256 KiB boundary. */
    ok=(st_probe_rom16()==0x16a5u && st_probe_rom31()==0x31b7u);
    printf("ROM 16,31: %s\n",ok?"PASS":"FAIL");
    printf("NO SRAM WRITES\n");
    for(;;)wait_vbl_done();
}
