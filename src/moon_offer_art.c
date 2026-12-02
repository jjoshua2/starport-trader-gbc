/* Native art-first moon offer experiment. GPL-2.0-or-later. */
#pragma bank 60
#include <gb/gb.h>
#include <gb/cgb.h>
#include "event_art.h"
#include "ui_colors.h"
#include "moon_offer_tiles.h"
#if ST_MOON_OFFER_COUNT > 128u
#error Moon art exceeds its disjoint VRAM allocation
#endif
static const palette_color_t moon_palette[8]={
    RGB(1,4,9),RGB(6,11,19),RGB(14,23,25),RGB(27,31,29),
    RGB(5,9,15),RGB(10,14,20),RGB(21,22,20),RGB(31,27,19)
};
/* Same foreground, LCD-on GDMA policy as the opt-in wide combat
 * experiment. No persistent scratch or unbounded wait. Bank 60 contains
 * the aligned source, and the current LCDC background addressing is
 * respected (unsigned $8000 or signed $9000 for tile 0). */
#ifndef ST_MOON_CPU_UPLOAD
static uint8_t early_vblank(void){
    uint8_t line=LY_REG;
    return line>=144u && line<=146u;
}
static uint8_t moon_dma_chunk(uint8_t tile,uint8_t count){
    const uint8_t *src=moon_offer_tiles+(uint16_t)tile*16u;
    uint16_t addr=(uint16_t)src,dst;
    uint8_t copied=0u;
    if((addr&15u) || addr<0x4000u ||
       addr>0x8000u-(uint16_t)count*16u ||
       !(HDMA5_REG&0x80u) || !(LCDC_REG&0x80u))return 0u;
    if(!early_vblank())wait_vbl_done();
    disable_interrupts();
    if(early_vblank() && (HDMA5_REG&0x80u)){
        dst=((LCDC_REG&0x10u)?0x8000u:0x9000u)+(uint16_t)tile*16u;
        VBK_REG=VBK_ATTRIBUTES;
        HDMA1_REG=(uint8_t)(addr>>8u);
        HDMA2_REG=(uint8_t)addr;
        HDMA3_REG=(uint8_t)(dst>>8u)&0x1fu;
        HDMA4_REG=(uint8_t)dst;
        HDMA5_REG=count-1u;
        copied=1u;
    }
    enable_interrupts();
    return copied;
}
#endif
void st_draw_moon_offer_art(void) __banked {
    set_bkg_palette(6u,2u,moon_palette);
    VBK_REG=VBK_ATTRIBUTES;
#ifdef ST_MOON_CPU_UPLOAD
    set_bkg_data(0u,ST_MOON_OFFER_COUNT,moon_offer_tiles);
#else
    /* At most 64 blocks per early VBlank, with safe CPU-copy fallback.
     * 64 blocks take about five scanlines at normal speed. */
    if(!moon_dma_chunk(0u,64u))
        set_bkg_data(0u,64u,moon_offer_tiles);
    if(!moon_dma_chunk(64u,ST_MOON_OFFER_COUNT-64u))
        set_bkg_data(64u,ST_MOON_OFFER_COUNT-64u,moon_offer_tiles+1024u);
#endif
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_tiles(0u,2u,20u,8u,moon_offer_attrs);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,2u,20u,8u,moon_offer_map);
    st_ui_color_row(10u,ST_UI_HEADING);
}
