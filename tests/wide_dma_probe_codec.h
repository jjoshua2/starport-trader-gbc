/* Diagnostic speed-first 64-byte copy/whole-tile mask kernels.
 * GPL-2.0-or-later. Oldcall, src/dst pointers; return advanced src in DE.
 * No calls, timer operations, VRAM writes, or bank changes.
 */
#ifndef ST_WIDE_DMA_PROBE_CODEC_H
#define ST_WIDE_DMA_PROBE_CODEC_H
#include <stdint.h>
static const uint8_t *wide_copy64(const uint8_t *src,uint8_t *dst) __sdcccall(0) __naked {
    __asm
        ldhl sp,#2
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld a,(hl+)
        ld h,(hl)
        ld l,a
        ld c,#4
001$:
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
        dec c
        jr nz,001$
        ret
    __endasm;
}
static const uint8_t *wide_tile_decode64(const uint8_t *src,uint8_t *dst) __sdcccall(0) __naked {
    __asm
        ldhl sp,#2
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld a,(hl+)
        ld h,(hl)
        ld l,a
        ld a,(de)
        inc de
        ld b,a
        ld c,#4
001$:
        srl b
        jr nc,002$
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
        jr 003$
002$:
        xor a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
        ld (hl+),a
003$:
        dec c
        jr nz,001$
        ret
    __endasm;
}
#endif
