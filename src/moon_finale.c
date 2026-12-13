/* Native Utopia finale. Transient display only, no career or save writes. */
#pragma bank 59
#include <gb/gb.h>
#include <gb/cgb.h>
#include "moon_finale.h"
#include "ui_colors.h"
#include "moon_finale_tiles.h"
#define LANDER_TILE 224u
#define LANDING_FRAMES 96u
#define FINALE_FRAMES 144u
static uint8_t elapsed;
static const palette_color_t lunar[8]={
    RGB(1,4,9),RGB(6,11,19),RGB(14,23,25),RGB(27,31,29),
    RGB(5,9,15),RGB(10,14,20),RGB(21,22,20),RGB(31,27,19)
};
static const palette_color_t gold[4]={
    RGB(2,4,10),RGB(13,9,23),RGB(23,18,28),RGB(31,27,17)
};
static const palette_color_t lander[4]={
    RGB(0,0,0),RGB(6,9,14),RGB(19,24,25),RGB(31,28,18)
};
#ifndef ST_FINALE_CPU_UPLOAD
static uint8_t early_vblank(void){
    uint8_t ly=LY_REG;return ly>=144u && ly<=145u;
}
static uint8_t transfer(const uint8_t *src,uint16_t dst,uint8_t blocks){
    uint16_t a=(uint16_t)src;
    uint8_t copied=0u;
    if((a&15u) || a<0x4000u || a>0x8000u-(uint16_t)blocks*16u ||
       !(HDMA5_REG&0x80u) || !(LCDC_REG&0x80u))return 0u;
    /* Each transfer gets its own fresh VBlank. Do not start another
     * batch merely because the previous batch returned on an early
     * scanline: emulator/hardware DMA progress and ISR timing differ. */
    wait_vbl_done();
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

static void upload(const uint8_t *tiles,uint8_t count,const uint8_t *map,const uint8_t *attrs,uint8_t rows){
    uint8_t done=0u;
    st_ui_colors_claim();
    set_bkg_palette(0u,1u,gold);
    set_bkg_palette(6u,2u,lunar);
    while(done<count){
        VBK_REG=VBK_ATTRIBUTES;
        uint8_t n=count-done;
        const uint8_t *src=tiles+(uint16_t)done*16u;
        if(n>64u)n=64u;
#ifndef ST_FINALE_CPU_UPLOAD
        {
            uint16_t base=(LCDC_REG&0x10u)?0x8000u:(done>=128u?0x8800u:0x9000u);
            uint16_t dst=base+(uint16_t)((done>=128u && !(LCDC_REG&0x10u))?done-128u:done)*16u;
            if(!transfer(src,dst,n))
                set_bkg_data(done,n,src);
        }
#else
        set_bkg_data(done,n,src);
#endif
        done+=n;
    }
    /* These short planes are published by the established blocking
     * GBDK tile-map writer, not DMA. The previous 36-block attribute
     * upload left 84 visible cells at zero in native CI. Explicitly
     * reselect bank 1 after tile uploads and bank 0 before publishing
     * indices. Keep the much larger pattern transfer accelerated. */
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_tiles(0u,0u,32u,rows,attrs);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,0u,32u,rows,map);
}
static void position_lander(uint8_t phase){
    uint8_t i,x,y;
    /* 24 positions, one update every 4 frames. No division or RNG. */
    if(phase>24u)phase=24u;
    x=106u-4u*phase;
    y=8u+((uint8_t)(phase*3u));
    if(y>72u)y=72u;
    for(i=0u;i<10u;i++){
        move_sprite(i,x+8u+8u*(i%5u),y+16u+(i>=5u?8u:0u));
    }
}
void st_moon_finale_begin(void) __banked {
    uint8_t i;
    elapsed=0u;
    HIDE_SPRITES;
    SPRITES_8x8;
    for(i=0u;i<40u;i++)hide_sprite(i);
    st_ui_colors_begin(1u);
    upload(moon_finale_tiles,ST_MOON_FINALE_TILES,moon_finale_map,moon_finale_attrs,18u);
    VBK_REG=VBK_ATTRIBUTES;
    set_sprite_data(LANDER_TILE,10u,moon_lander_tiles);
    VBK_REG=VBK_TILES;
    set_sprite_palette(7u,1u,lander);
    for(i=0u;i<10u;i++){
        set_sprite_tile(i,LANDER_TILE+i);
        set_sprite_prop(i,S_BANK|7u);
    }
    position_lander(0u);
    SHOW_SPRITES;
}
uint8_t st_moon_finale_poll(uint8_t hit) __banked {
    if((hit&(J_A|J_B|J_START|J_SELECT)) || ++elapsed>=FINALE_FRAMES){
        HIDE_SPRITES;
        return 1u;
    }
    if(elapsed<=LANDING_FRAMES && !(elapsed&3u))position_lander(elapsed>>2u);
    return 0u;
}
void st_moon_finale_summary(void) __banked {
    HIDE_SPRITES;
    upload(moon_summary_tiles,ST_MOON_SUMMARY_TILES,moon_summary_map,moon_summary_attrs,8u);
}

#ifdef ST_ACHIEVEMENT_REVIEW
/* Summary patterns remain resident. Each map has a 32-cell stride. */
void st_moon_summary_header(void) __banked {
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_tiles(0u,0u,32u,3u,moon_summary_attrs);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,0u,32u,3u,moon_summary_map);
}
#endif
