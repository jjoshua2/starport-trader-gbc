/* Native art-first moon offer experiment. GPL-2.0-or-later. */
#pragma bank 32
#include <gb/gb.h>
#include <gb/cgb.h>
#include "event_art.h"
#include "ui_colors.h"
#include "moon_offer_tiles.h"
#ifdef ST_WIDE_JAREK_OFFER
#include "jarek_offer_tiles.h"
#if ST_JAREK_OFFER_COUNT > 128u
#error Jarek art exceeds its disjoint VRAM allocation
#endif
static const palette_color_t jarek_palette[8]={
    RGB(3,5,9),RGB(12,11,13),RGB(23,17,11),RGB(31,27,20),
    RGB(2,4,9),RGB(5,11,18),RGB(12,23,25),RGB(26,31,29)
};
#endif
#if ST_MOON_OFFER_COUNT > 128u
#error Moon art exceeds its disjoint VRAM allocation
#endif
static const palette_color_t moon_palette[8]={
    RGB(1,4,9),RGB(6,11,19),RGB(14,23,25),RGB(27,31,29),
    RGB(5,9,15),RGB(10,14,20),RGB(21,22,20),RGB(31,27,19)
};
/* Same foreground, LCD-on GDMA policy as the opt-in wide combat
 * experiment. No persistent scratch or unbounded wait. Bank 32 contains
 * the aligned source, and the current LCDC background addressing is
 * respected (unsigned $8000 or signed $9000 for tile 0). */
#ifndef ST_MOON_CPU_UPLOAD
static uint8_t early_vblank(void){
    uint8_t line=LY_REG;
    return line>=144u && line<=146u;
}
static uint8_t story_dma_chunk(const uint8_t *src,uint8_t tile,uint8_t count){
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
/* All pointers refer to this same mapped ROM bank. */
static void draw_wide_story(const palette_color_t *palette,const uint8_t *tiles,
                            uint8_t count,const uint8_t *attrs,const uint8_t *map){
    set_bkg_palette(6u,2u,palette);
    VBK_REG=VBK_ATTRIBUTES;
#ifdef ST_MOON_CPU_UPLOAD
    set_bkg_data(0u,count,tiles);
#else
    uint8_t first=count>64u?64u:count;
    if(!story_dma_chunk(tiles,0u,first))
        set_bkg_data(0u,first,tiles);
    if(count>first && !story_dma_chunk(tiles+1024u,64u,count-first))
        set_bkg_data(64u,count-first,tiles+1024u);
#endif
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_tiles(0u,2u,20u,8u,attrs);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,2u,20u,8u,map);
    st_ui_color_row(10u,ST_UI_HEADING);
}
void st_draw_moon_offer_art(void) __banked {
    draw_wide_story(moon_palette,moon_offer_tiles,ST_MOON_OFFER_COUNT,moon_offer_attrs,moon_offer_map);
}
#ifdef ST_WIDE_JAREK_OFFER
void st_draw_jarek_offer_art(void) __banked {
    draw_wide_story(jarek_palette,jarek_offer_tiles,ST_JAREK_OFFER_COUNT,jarek_offer_attrs,jarek_offer_map);
}
#endif
