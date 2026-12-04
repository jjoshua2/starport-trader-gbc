/* Shared bank-local CGB WRAM copy kernel. GPL-2.0-or-later.
 *
 * Instantiate once per needed bank by defining ST_WRAM_COPY_BANK (2..7)
 * and ST_WRAM_COPY_CHUNK (a private function name) before inclusion.
 * No include guard: the standalone diagnostic instantiates all six.
 * The machine instructions are the proven #154/#261 routines, except
 * for the compile-time immediate bank selector. No ROM banking calls,
 * persistent ordinary data, or use of the stack while remapped.
 * The optional batched path uses four temporary stack bytes in bank 1.
 *
 * Contract: foreground with IME enabled and SVBK 1 (0 aliases 1);
 * live points into ordinary C000-DFFF, spare into D000-DFFF in the
 * selected bank. Count is 1..128, neither interval may cross its
 * bank boundary; caller splits at CFFF/D000. Restore is 0 (store)
 * or 1 (load). Oldcall ABI: live at SP+2, spare at SP+4,
 * count at SP+6, restore at SP+8. Count/restore low bytes suffice.
 * No CALL/PUSH/POP/RET or stack-backed accesses while another bank
 * is selected. Restore bank 1 before EI/RET. For bank-1 live data,
 * ferry bytes through registers. The optional ST_WRAM_COPY_BATCH4
 * path ferries four at a time, saving/restoring counters and pointers
 * only while bank 1 is selected. Never invoke with interrupts disabled.
 */
#include <stdint.h>
#if !defined(ST_WRAM_COPY_BANK) || !defined(ST_WRAM_COPY_CHUNK)
#error Define WRAM copy bank and private function name before inclusion
#endif
#if ST_WRAM_COPY_BANK < 2 || ST_WRAM_COPY_BANK > 7
#error Spare WRAM bank must be 2 through 7
#endif
static void ST_WRAM_COPY_CHUNK(uint8_t *live,uint8_t *spare,uint16_t count,
                            uint16_t restore) __sdcccall(0) __naked {
    __asm
        ldhl sp,#2
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        push de
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld b,(hl)
        inc hl
        inc hl
        ld a,(hl)
        pop hl
        di
        or a
#ifdef ST_WRAM_COPY_BATCH4
        jp nz,005$
#else
        jr nz,005$
#endif
        ld a,h
        cp #0xd0
        jr nc,003$
        ld a,#ST_WRAM_COPY_BANK
        ld (0xff70),a
001$:
        ld a,(hl+)
        ld (de),a
        inc de
        dec b
        jr nz,001$
#ifdef ST_WRAM_COPY_BATCH4
        jp 009$
#else
        jr 009$
#endif
003$:
#ifdef ST_WRAM_COPY_BATCH4
        ; Four bytes per bank switch. B=count and HL=source are saved
        ; on the LIVE stack. HL then holds the final two payload bytes.
        ld a,b
        cp #4
        jr c,004$
        push bc
        push hl
        ld a,(hl+)
        ld b,a
        ld a,(hl+)
        ld c,a
        ld a,(hl+)
        ld h,(hl)
        ld l,a
        ld a,#ST_WRAM_COPY_BANK
        ldh (#0x70),a
        ld a,b
        ld (de),a
        inc de
        ld a,c
        ld (de),a
        inc de
        ld a,l
        ld (de),a
        inc de
        ld a,h
        ld (de),a
        inc de
        ld a,#1
        ldh (#0x70),a
        pop hl
        inc hl
        inc hl
        inc hl
        inc hl
        pop bc
        ld a,b
        sub #4
        ld b,a
        jp z,009$
        jr 003$
004$:
#endif
        ; Live bytes in bank 1; ferry through C to the selected spare bank.
        ld a,(hl+)
        ld c,a
        ld a,#ST_WRAM_COPY_BANK
        ld (0xff70),a
        ld a,c
        ld (de),a
        inc de
        ld a,#1
        ld (0xff70),a
        dec b
#ifdef ST_WRAM_COPY_BATCH4
        jr nz,004$
#else
        jr nz,003$
#endif
#ifdef ST_WRAM_COPY_BATCH4
        jp 009$
#else
        jr 009$
#endif
005$:
        ld a,h
        cp #0xd0
        jr nc,007$
        ld a,#ST_WRAM_COPY_BANK
        ld (0xff70),a
006$:
        ld a,(de)
        inc de
        ld (hl+),a
        dec b
        jr nz,006$
#ifdef ST_WRAM_COPY_BATCH4
        jp 009$
#else
        jr 009$
#endif
007$:
#ifdef ST_WRAM_COPY_BATCH4
        ; Restore uses the same HL=source/DE=destination convention.
        ld a,h
        ld h,d
        ld d,a
        ld a,l
        ld l,e
        ld e,a
071$:
        ld a,b
        cp #4
        jr c,072$
        push bc
        push hl
        ld a,#ST_WRAM_COPY_BANK
        ldh (#0x70),a
        ld a,(hl+)
        ld b,a
        ld a,(hl+)
        ld c,a
        ld a,(hl+)
        ld h,(hl)
        ld l,a
        ld a,#1
        ldh (#0x70),a
        ld a,b
        ld (de),a
        inc de
        ld a,c
        ld (de),a
        inc de
        ld a,l
        ld (de),a
        inc de
        ld a,h
        ld (de),a
        inc de
        pop hl
        inc hl
        inc hl
        inc hl
        inc hl
        pop bc
        ld a,b
        sub #4
        ld b,a
        jp z,009$
        jr 071$
072$:
        ld a,#ST_WRAM_COPY_BANK
        ldh (#0x70),a
        ld a,(hl+)
        ld c,a
        ld a,#1
        ldh (#0x70),a
        ld a,c
        ld (de),a
        inc de
        dec b
        jr nz,072$
#else
        ld a,#ST_WRAM_COPY_BANK
        ld (0xff70),a
        ld a,(de)
        inc de
        ld c,a
        ld a,#1
        ld (0xff70),a
        ld a,c
        ld (hl+),a
        dec b
        jr nz,007$
#endif
009$:
        ld a,#1
        ld (0xff70),a
        ei
        ret
    __endasm;
}
#undef ST_WRAM_COPY_CHUNK
#undef ST_WRAM_COPY_BATCH4
#undef ST_WRAM_COPY_BANK
