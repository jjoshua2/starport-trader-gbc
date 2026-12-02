/* Art-first narrative display. GPL-2.0-or-later. */
#pragma bank 33
#include <gb/gb.h>
#include <gb/cgb.h>
#include "event_art.h"
#include "ui_font.h"
#include "jarek_offer_tiles.h"
#if ST_JAREK_OFFER_COUNT > 192u
#error Story scene overlaps reserved heading tiles
#endif
static const palette_color_t jarek_palette[8]={
    RGB(2,4,9),RGB(7,12,18),RGB(23,17,11),RGB(31,27,20),
    RGB(2,4,9),RGB(7,12,18),RGB(12,23,25),RGB(26,31,29)
};
/* Same bounded LCD-on foreground GDMA policy as verified moon scene.
 * Map uses native 32-column stride. Never cross signed tile boundary. */
#ifndef ST_MOON_CPU_UPLOAD
static uint8_t early_vblank(void){
    uint8_t ly=LY_REG;return ly>=144u && ly<=146u;
}
static uint8_t transfer(const uint8_t *src,uint16_t dst,uint8_t blocks){
    uint16_t a=(uint16_t)src;
    uint8_t copied=0u;
    if((a&15u) || a<0x4000u || a>0x8000u-(uint16_t)blocks*16u ||
       !(HDMA5_REG&0x80u) || !(LCDC_REG&0x80u))return 0u;
    if(!early_vblank())wait_vbl_done();
    disable_interrupts();
    if(early_vblank() && (HDMA5_REG&0x80u)){
        HDMA1_REG=(uint8_t)(a>>8u);HDMA2_REG=(uint8_t)a;
        HDMA3_REG=(uint8_t)(dst>>8u)&0x1fu;HDMA4_REG=(uint8_t)dst;
        HDMA5_REG=blocks-1u;copied=1u;
    }
    enable_interrupts();
    return copied;
}
#endif
void st_draw_jarek_offer_art(void) __banked {
    set_bkg_palette(6u,2u,jarek_palette);
    VBK_REG=VBK_ATTRIBUTES;
#ifdef ST_MOON_CPU_UPLOAD
    set_bkg_data(0u,ST_JAREK_OFFER_COUNT,jarek_offer_tiles);
    set_bkg_tiles(0u,0u,32u,18u,jarek_offer_attrs);
#else
    {
        uint16_t tile_base=(LCDC_REG&0x10u)?0x8000u:0x9000u;
        uint16_t map_base=(LCDC_REG&0x08u)?0x9c00u:0x9800u;
        if(!transfer(jarek_offer_tiles,tile_base,64u))
            set_bkg_data(0u,64u,jarek_offer_tiles);
        if(!transfer(jarek_offer_tiles+1024u,tile_base+1024u,64u))
            set_bkg_data(64u,64u,jarek_offer_tiles+1024u);
#if ST_JAREK_OFFER_COUNT > 128u
        if(!transfer(jarek_offer_tiles+2048u,0x8800u,ST_JAREK_OFFER_COUNT-128u))
            set_bkg_data(128u,ST_JAREK_OFFER_COUNT-128u,jarek_offer_tiles+2048u);
#endif
        if(!transfer(jarek_offer_attrs,map_base,36u))
            set_bkg_tiles(0u,0u,32u,18u,jarek_offer_attrs);
    }
#endif
    VBK_REG=VBK_TILES;
#ifdef ST_MOON_CPU_UPLOAD
    set_bkg_tiles(0u,0u,32u,18u,jarek_offer_map);
#else
    if(!transfer(jarek_offer_map,(LCDC_REG&0x08u)?0x9c00u:0x9800u,36u))
        set_bkg_tiles(0u,0u,32u,18u,jarek_offer_map);
#endif
    st_ui_load_story_medium_caps();
    VBK_REG=VBK_TILES;
}
