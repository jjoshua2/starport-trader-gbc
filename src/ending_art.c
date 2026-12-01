/* Original static ending vignettes; GPL-2.0-or-later. */
#pragma bank 4
#include <gb/gb.h>
#include <gb/cgb.h>
#include "ui_colors.h"
#include "ending_art.h"
#include "ending_tiles.h"
#define SPACE RGB(2,4,10)
static const palette_color_t art_palette[3][4]={
    {SPACE,RGB(13,10,8),RGB(25,19,8),RGB(31,28,17)},
    {SPACE,RGB(13,5,9),RGB(24,10,12),RGB(31,24,16)},
    {SPACE,RGB(5,11,19),RGB(11,23,25),RGB(23,31,30)}
};
static const palette_color_t text_palette[3][4]={
    {SPACE,RGB(13,9,23),RGB(23,18,28),RGB(31,27,17)},
    {SPACE,RGB(13,8,18),RGB(25,15,19),RGB(31,24,19)},
    {SPACE,RGB(6,13,20),RGB(15,23,28),RGB(25,30,31)}
};
#ifndef ST_ENDING_RAW_ART
/* Same-bank SM83 kernel. Oldcall stack: src +2, dst +4, block count +6;
 * return the advanced ROM pointer in DE. Caller supplies 2..16 blocks.
 * Each byte mask is followed by its set-bit literals. Rotate in a
 * sentinel at bit 7, then shift until it leaves, emitting exactly eight
 * bytes per mask. LD A,#0 deliberately preserves the carry flag.
 * Only register and bounded stack-buffer accesses; no VRAM or bank
 * switching, no interrupt masking, no persistent WRAM. */
static const uint8_t *unpack_blocks(const uint8_t *src,uint8_t *dst,uint8_t blocks) __sdcccall(0) __naked {
    __asm
        ldhl sp,#2
        ld c,(hl)
        inc hl
        ld b,(hl)
        inc hl
        ld e,(hl)
        inc hl
        ld d,(hl)
        inc hl
        ld a,(hl)
        ld h,b
        ld l,c
        ld c,a
001$:
        ld a,(hl+)
        ld b,a
        scf
        rr b
002$:
        ld a,#0
        jr nc,003$
        ld a,(hl+)
003$:
        ld (de),a
        inc de
        srl b
        jr nz,002$
        dec c
        jr nz,001$
        ld d,h
        ld e,l
        ret
    __endasm;
}
#endif
void st_draw_ending_art(uint8_t kind) __banked {
    if(kind>2u)kind=2u;
    /* Bank 1 patterns, palette 6: never overwrite the console font.
     * Shared attribute cleanup restores later title/menu rendering. */
    st_ui_colors_claim();
    set_bkg_palette(0u,1u,text_palette[kind]);
    set_bkg_palette(6u,1u,art_palette[kind]);
    VBK_REG=VBK_ATTRIBUTES;
#ifdef ST_ENDING_RAW_ART
    /* Diagnostic reference: exact original uncompressed renderer. */
    set_bkg_data(0u,ST_ENDING_TILE_COUNT,ending_patterns);
#else
    {
        const uint8_t *src=ending_patterns;
        uint8_t tiles[128],base=0u,groups=ST_ENDING_GROUP_COUNT;
        uint8_t scene=(uint8_t)(1u<<kind);
        while(groups--){
            uint8_t use=*src++,count=*src++;
            uint16_t bytes=*src++;
            bytes|=(uint16_t)*src++<<8;
            if(!(use&scene)){src+=bytes;base+=count;continue;}
            while(count){
                uint8_t n=count>8u?8u:count;
                src=unpack_blocks(src,tiles,(uint8_t)(n*2u));
                set_bkg_data(base,n,tiles);
                base+=n;count-=n;
            }
        }
    }
#endif
    VBK_REG=VBK_TILES;
    set_bkg_tiles(1u,2u,18u,6u,ending_maps[kind]);
    fill_bkg_rect_attributes(1u,2u,18u,6u,14u);
    VBK_REG=VBK_TILES;
}
