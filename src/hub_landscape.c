/* Larger persistent hub panorama. GPL-2.0-or-later. */
#pragma bank 29
#include <gb/gb.h>
#include <gb/cgb.h>
#include "hub_landscape.h"
#include "hub_landscape_tiles.h"
#define SPACE RGB(1,4,9)
static const palette_color_t dock_inks[8][4]={
    {SPACE,RGB(9,5,6),RGB(19,12,9),RGB(31,25,15)},
    {SPACE,RGB(5,11,8),RGB(13,21,12),RGB(27,30,17)},
    {SPACE,RGB(8,10,16),RGB(16,19,22),RGB(29,29,26)},
    {SPACE,RGB(12,8,7),RGB(21,16,13),RGB(31,28,19)},
    {SPACE,RGB(10,7,10),RGB(19,13,15),RGB(30,24,16)},
    {SPACE,RGB(7,10,15),RGB(16,19,23),RGB(31,25,14)},
    {SPACE,RGB(5,10,15),RGB(11,21,23),RGB(22,31,28)},
    {SPACE,RGB(8,7,19),RGB(13,20,29),RGB(26,30,31)}
};
/* Same public government grouping as the approach-vista design. */
static const uint8_t government_accent[17]={0,1,0,0,1,4,0,3,3,2,3,2,0,0,0,4,2};
/* The interactive prototype uses three screen-local art ramps. 1 and 2
 * also serve the heading and info HUD, so keep their text high contrast.
 * 3..5 remain the condition gauges, 6 the selected sign. */
static const palette_color_t terminal_inks[2][4]={
    {SPACE,RGB(12,10,18),RGB(22,17,23),RGB(31,29,23)},
    {SPACE,RGB(4,13,18),RGB(9,23,24),RGB(23,31,29)}
};
static const palette_color_t terminal_sky[4]={
    SPACE,RGB(8,10,19),RGB(16,21,29),RGB(28,30,31)
};
static const palette_color_t terminal_selected_ink[4]={
    SPACE,RGB(8,10,19),RGB(16,21,29),RGB(31,28,13)
};
void st_terminal_sign_focus(uint8_t item,uint8_t selected) __banked {
    const uint8_t *sign=terminal_signs+3u*item;
    uint8_t x=sign[0],row=sign[1],tile;
    tile=selected?terminal_selected[item]:terminal_map[(uint16_t)row*20u+x];
    VBK_REG=VBK_TILES;
    set_bkg_tiles(x,row+3u,1u,1u,&tile);
    fill_bkg_rect_attributes(x,row+3u,sign[2],1u,selected?14u:15u);
    VBK_REG=VBK_TILES;
}
/* The large static terminal needs faster full redraws than CPU uploads.
 * Use the same guarded VBlank-only ROM-direct transfer principle as
 * the wide-combat benchmark, with the console's signed/unsigned BG
 * addressing and 91/31/rest blocks kept in separate safe windows.
 * Never round down a bad source, disable the LCD, or launch HBlank DMA.
 * Fall back to the ordinary GBDK copy for any unaligned/unsafe window. */
typedef char terminal_upload_bounds[(ST_TERMINAL_TILES>122u && ST_TERMINAL_TILES<=213u)?1:-1];
static void terminal_upload(uint8_t tile,uint8_t count,const uint8_t *p){
    uint16_t src=(uint16_t)p,bytes=(uint16_t)count*16u;
    uint16_t dest=(uint16_t)tile*16u+((tile<128u && !(LCDC_REG&0x10u))?0x9000u:0x8000u);
    uint8_t done=0u;
    if(!(src&15u) && src>=0x4000u && src<=0x8000u-bytes &&
       count<=91u && (LCDC_REG&0x80u) && (HDMA5_REG&0x80u)){
        if(LY_REG<144u || LY_REG>145u)wait_vbl_done();
        disable_interrupts();
        if(LY_REG>=144u && LY_REG<=145u && (HDMA5_REG&0x80u)){
            HDMA1_REG=(uint8_t)(src>>8u);
            HDMA2_REG=(uint8_t)src;
            HDMA3_REG=(uint8_t)(dest>>8u)&0x1fu;
            HDMA4_REG=(uint8_t)dest;
            HDMA5_REG=count-1u;
            done=1u;
        }
        enable_interrupts();
    }
    if(!done)set_bkg_data(tile,count,p);
}
static void draw_terminal(uint8_t accent){
    set_bkg_palette(1u,2u,terminal_inks[0]);
    set_bkg_palette(0u,1u,terminal_sky);
    set_bkg_palette(7u,1u,terminal_sky);
    set_bkg_palette(6u,1u,terminal_selected_ink);
    VBK_REG=VBK_ATTRIBUTES;
    terminal_upload(0u,91u,terminal_patterns);
    terminal_upload(97u,31u,terminal_patterns+91u*16u);
    terminal_upload(128u,ST_TERMINAL_TILES-122u,terminal_patterns+122u*16u);
    set_bkg_data(255u,1u,terminal_plaques+(uint16_t)accent*16u);
    set_bkg_tiles(0u,3u,20u,14u,terminal_attrs);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,3u,20u,14u,terminal_map);
}
void st_draw_hub_landscape(uint8_t tech,uint8_t politics) __banked {
    uint8_t accent=politics<17u?government_accent[politics]:0u;
    if(tech>=8u)tech=0u;
    if(tech==7u){draw_terminal(accent);return;}
    set_bkg_palette(7u,1u,dock_inks[tech]);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(100u,hub_counts[tech],hub_patterns[tech]);
    set_bkg_data(166u,1u,hub_plaques[tech*5u+accent]);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(12u,7u,8u,9u,hub_maps[tech]);
    fill_bkg_rect_attributes(12u,7u,8u,9u,15u);
    VBK_REG=VBK_TILES;
}
