/* Fixed 64-byte zero-mask decoder for native GBC hull assets.
 * GPL-2.0-or-later. Source/output pointers may be unaligned.
 * Shared unchanged by the production experiment and standalone probe.
 */
#ifndef ST_WIDE_MASK_DECODE_H
#define ST_WIDE_MASK_DECODE_H
#include <stdint.h>

#if defined(ST_WIDE_C_REFERENCE) || defined(ST_WIDE_DECODE_BENCH)
static const uint8_t *wide_decode_c(const uint8_t *src,uint8_t *dst){
    uint8_t group,i,mask;
    for(group=0u;group<8u;group++){
        mask=*src++;
        for(i=0u;i<8u;i++){
            *dst++=(mask&1u)?*src++:0u;
            mask>>=1u;
        }
    }
    return src;
}
#endif

#if !defined(ST_WIDE_C_REFERENCE) || defined(ST_WIDE_DECODE_BENCH)
/* SM83 oldcall: src at SP+2, dst at SP+4, updated src returned in DE.
 * Eight groups; common all-zero and all-literal groups bypass individual
 * bit tests. Mixed masks are unrolled. HL auto-increments the WRAM
 * destination; no VRAM, bank switching, interrupt or stack-bank changes.
 */
static const uint8_t *wide_decode_asm(const uint8_t *src,uint8_t *dst) __sdcccall(0) __naked {
    __asm
        ldhl sp,#2
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld a,(hl+)
        ld h,(hl)
        ld l,a
        ld c,#8
001$:
        ld a,(de)
        inc de
        or a
        jr nz,002$
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        dec c
        jr nz,001$
        ret
002$:
        cp #0xff
        jr z,003$
        ld b,a
        xor a
        srl b
        jr nc,20$
        ld a,(de)
        inc de
20$:
        ld (hl+),a
        xor a
        srl b
        jr nc,21$
        ld a,(de)
        inc de
21$:
        ld (hl+),a
        xor a
        srl b
        jr nc,22$
        ld a,(de)
        inc de
22$:
        ld (hl+),a
        xor a
        srl b
        jr nc,23$
        ld a,(de)
        inc de
23$:
        ld (hl+),a
        xor a
        srl b
        jr nc,24$
        ld a,(de)
        inc de
24$:
        ld (hl+),a
        xor a
        srl b
        jr nc,25$
        ld a,(de)
        inc de
25$:
        ld (hl+),a
        xor a
        srl b
        jr nc,26$
        ld a,(de)
        inc de
26$:
        ld (hl+),a
        xor a
        srl b
        jr nc,27$
        ld a,(de)
        inc de
27$:
        ld (hl+),a
        jr 004$
003$:
        ld a,(de)
        inc de
        ld (hl+),a
        ld a,(de)
        inc de
        ld (hl+),a
        ld a,(de)
        inc de
        ld (hl+),a
        ld a,(de)
        inc de
        ld (hl+),a
        ld a,(de)
        inc de
        ld (hl+),a
        ld a,(de)
        inc de
        ld (hl+),a
        ld a,(de)
        inc de
        ld (hl+),a
        ld a,(de)
        inc de
        ld (hl+),a
004$:
        dec c
        jp nz,001$
        ret
    __endasm;
}
#endif
#endif
