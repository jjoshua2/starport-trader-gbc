/* Shared native 2bpp tile kernels. GPL-2.0-or-later.
 * Select the kernels needed by this translation unit before including.
 * Keep code and compressed ROM source in the SAME switchable bank:
 * a banked call would invalidate the input pointer. Destination is WRAM,
 * not VRAM. No persistent scratch, ISR/IME changes, DMA, or bank switches.
 * The generated stream is trusted and must be validated at build time.
 * Return advanced source; caller owns output length and VRAM upload.
 */
#include <stdint.h>

#if defined(ST_TILE_CODEC_BYTES) && !defined(ST_TILE_CODEC_BYTES_DEFINED)
#define ST_TILE_CODEC_BYTES_DEFINED
/* SM83 oldcall: src at SP+2, dst at SP+4, updated src returned in DE.
 * Count at SP+6 (0..255 groups of eight bytes); zero count is a no-op.
 * Common all-zero and all-literal groups bypass individual
 * bit tests. Mixed masks are unrolled. HL auto-increments the WRAM
 * destination; no VRAM, bank switching, interrupt or stack-bank changes.
 */
static const uint8_t *st_tile_decode_bytes(const uint8_t *src,uint8_t *dst,uint8_t groups) __sdcccall(0) __naked {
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
        or a
        ret z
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

#if defined(ST_TILE_CODEC_FOUR) && !defined(ST_TILE_CODEC_FOUR_DEFINED)
#define ST_TILE_CODEC_FOUR_DEFINED
/* One low-nibble presence mask, then nonempty 16-byte tiles. Emits
 * exactly 64 bytes. Use raw uploads for a final partial four-tile group. */
static const uint8_t *st_tile_decode_four_tiles(const uint8_t *src,uint8_t *dst) __sdcccall(0) __naked {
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

#if defined(ST_TILE_CODEC_COPY) && !defined(ST_TILE_CODEC_COPY_DEFINED)
#define ST_TILE_CODEC_COPY_DEFINED
/* Benchmark reference: copy exactly 64 bytes in registers. */
static const uint8_t *st_tile_copy64(const uint8_t *src,uint8_t *dst) __sdcccall(0) __naked {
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
#endif
