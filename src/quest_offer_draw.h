/* Compile-time specialized wide quest renderer. Include once per scene's
 * ROM bank: pointers remain in that bank and there is no runtime generic
 * scene descriptor. SPDX-License-Identifier: GPL-2.0-or-later */
#if ST_SCENE_COUNT <= 64u || ST_SCENE_COUNT > 192u
#error Quest art outside reserved transfer/VRAM range
#endif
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
void ST_SCENE_DRAW(void) __banked {
    /* Font patterns occupy 200..225, outside the scene's <=192 tiles.
     * Load them before the map references them, using the time before
     * the first bounded art transfer rather than delaying live dialogue. */
    st_ui_load_story_medium_caps();
    set_bkg_palette(6u,2u,ST_SCENE_PALETTE);
    VBK_REG=VBK_ATTRIBUTES;
#ifdef ST_MOON_CPU_UPLOAD
    set_bkg_data(0u,ST_SCENE_COUNT,ST_SCENE_TILES);
    set_bkg_tiles(0u,0u,32u,18u,ST_SCENE_ATTRS);
#else
    {
        uint16_t tile_base=(LCDC_REG&0x10u)?0x8000u:0x9000u;
        uint16_t map_base=(LCDC_REG&0x08u)?0x9c00u:0x9800u;
        if(!transfer(ST_SCENE_TILES,tile_base,64u))
            set_bkg_data(0u,64u,ST_SCENE_TILES);
#if ST_SCENE_COUNT > 128u
        if(!transfer(ST_SCENE_TILES+1024u,tile_base+1024u,64u))
            set_bkg_data(64u,64u,ST_SCENE_TILES+1024u);
        if(!transfer(ST_SCENE_TILES+2048u,0x8800u,ST_SCENE_COUNT-128u))
            set_bkg_data(128u,ST_SCENE_COUNT-128u,ST_SCENE_TILES+2048u);
#else
        if(!transfer(ST_SCENE_TILES+1024u,tile_base+1024u,ST_SCENE_COUNT-64u))
            set_bkg_data(64u,ST_SCENE_COUNT-64u,ST_SCENE_TILES+1024u);
#endif
        if(!transfer(ST_SCENE_ATTRS,map_base,36u))
            set_bkg_tiles(0u,0u,32u,18u,ST_SCENE_ATTRS);
    }
#endif
    VBK_REG=VBK_TILES;
#ifdef ST_MOON_CPU_UPLOAD
    set_bkg_tiles(0u,0u,32u,18u,ST_SCENE_MAP);
#else
    if(!transfer(ST_SCENE_MAP,(LCDC_REG&0x08u)?0x9c00u:0x9800u,36u))
        set_bkg_tiles(0u,0u,32u,18u,ST_SCENE_MAP);
#endif
    VBK_REG=VBK_TILES;
}
