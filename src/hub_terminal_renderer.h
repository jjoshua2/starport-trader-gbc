/* Shared per-ROM-bank terminal renderer. Each caller supplies its own
 * aligned tile/map arrays, palette ramps and exported function names.
 * GPL-2.0-or-later. */
void st_terminal_sign_focus(uint8_t item,uint8_t selected) __banked {
    const uint8_t *sign=terminal_signs+3u*item;
    uint8_t x=sign[0],row=sign[1],tile;
    tile=selected?terminal_selected[item]:terminal_map[(uint16_t)row*20u+x];
    VBK_REG=VBK_TILES;
    set_bkg_tiles(x,row+3u,1u,1u,&tile);
    fill_bkg_rect_attributes(x,row+3u,sign[2],1u,selected?14u:15u);
    VBK_REG=VBK_TILES;
}
/* Aligned raw ROM transfers, only in a checked early VBlank. General
 * DMA takes 32 dots per 16-byte block; a 103-block batch takes under
 * 8 of the 10 VBlank lines. LCD stays on, no HBlank transfers, no
 * interrupts/bank changes during the batch. Any failed guard uses
 * the ordinary GBDK copies rather than an invalid DMA address.
 */
typedef char terminal_upload_bounds[(ST_TERMINAL_TILES>122u && ST_TERMINAL_TILES<=210u)?1:-1];
static uint8_t terminal_dma_source(const uint8_t *p,uint8_t n){
    uint16_t src=(uint16_t)p;
    return !(src&15u) && src>=0x4000u && src<=0x8000u-(uint16_t)n*16u;
}
static uint8_t terminal_dma_begin(void){
    if(!(LCDC_REG&0x80u) || !(HDMA5_REG&0x80u))return 0u;
    if(LY_REG<144u || LY_REG>145u)wait_vbl_done();
    disable_interrupts();
    if(LY_REG>=144u && LY_REG<=145u && (HDMA5_REG&0x80u))return 1u;
    enable_interrupts();
    return 0u;
}
static void terminal_dma(const uint8_t *p,uint16_t dest,uint8_t count){
    uint16_t src=(uint16_t)p;
    HDMA1_REG=(uint8_t)(src>>8u);
    HDMA2_REG=(uint8_t)src;
    HDMA3_REG=(uint8_t)(dest>>8u)&0x1fu;
    HDMA4_REG=(uint8_t)dest;
    HDMA5_REG=count-1u;
}
static uint16_t terminal_tile_address(uint8_t tile){
    return (uint16_t)tile*16u+((tile<128u && !(LCDC_REG&0x10u))?0x9000u:0x8000u);
}
static void terminal_upload(uint8_t tile,uint8_t count,const uint8_t *p){
    if(terminal_dma_source(p,count) && terminal_dma_begin()){
        terminal_dma(p,terminal_tile_address(tile),count);
        enable_interrupts();
    }else set_bkg_data(tile,count,p);
}
/* Complete CPU fallback; always replace both visible map planes. */
static void terminal_maps_cpu(void){
    VBK_REG=VBK_TILES;
    fill_bkg_rect_attributes(0u,0u,20u,3u,0u);
    fill_bkg_rect_attributes(0u,17u,20u,1u,0u);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_tiles(0u,3u,20u,14u,terminal_attrs);
    VBK_REG=VBK_TILES;
    fill_bkg_rect(0u,0u,20u,3u,0u);
    fill_bkg_rect(0u,17u,20u,1u,0u);
    set_bkg_tiles(0u,3u,20u,14u,terminal_map);
}
/* Last 31 signed-side patterns plus both 36-block padded map planes.
 * The total of 103 blocks is deliberately bounded in one VBlank.
 * No stale attributes in the HUD or help row, even after another page.
 */
static void terminal_finish(const uint8_t *patterns){
    if(!(LCDC_REG&0x08u) &&
       terminal_dma_source(patterns,31u) &&
       terminal_dma_source(terminal_attrs_dma,36u) &&
       terminal_dma_source(terminal_map_dma,36u) &&
       terminal_dma_begin()){
        terminal_dma(patterns,terminal_tile_address(97u),31u);
        terminal_dma(terminal_attrs_dma,0x9800u,36u);
        VBK_REG=VBK_TILES;
        terminal_dma(terminal_map_dma,0x9800u,36u);
        enable_interrupts();
        return;
    }
    set_bkg_data(97u,31u,patterns);
    terminal_maps_cpu();
}
static void terminal_palettes(void){
    set_bkg_palette(1u,2u,terminal_inks[0]);
    set_bkg_palette(0u,1u,terminal_sky);
    set_bkg_palette(7u,1u,terminal_sky);
    set_bkg_palette(6u,1u,terminal_selected_ink);
}
/* Proven same-port return: tile patterns (including plaque and hull)
 * still belong to the current port. Reinstall palettes and the full map.
 * The 72-block map transfer fits the existing guarded VBlank budget.
 * Never read VRAM to infer ownership, never retain dynamic game data. */
void st_restore_terminal_landscape(uint8_t notice_only) __banked {
    if(notice_only){
        /* Restore from this port's ROM. Do not disturb the HUD, cursor,
         * achievement banner, sprites or palettes during a timeout. */
        const uint8_t offset=(ST_HUB_NOTICE_ROW-3u)*20u;
        VBK_REG=VBK_TILES;
        set_bkg_tiles(0u,ST_HUB_NOTICE_ROW,20u,1u,terminal_map+offset);
        VBK_REG=VBK_ATTRIBUTES;
        set_bkg_tiles(0u,ST_HUB_NOTICE_ROW,20u,1u,terminal_attrs+offset);
        VBK_REG=VBK_TILES;
        return;
    }
    terminal_palettes();
    if(!(LCDC_REG&0x08u) &&
       terminal_dma_source(terminal_attrs_dma,36u) &&
       terminal_dma_source(terminal_map_dma,36u) &&
       terminal_dma_begin()){
        VBK_REG=VBK_ATTRIBUTES;
        terminal_dma(terminal_attrs_dma,0x9800u,36u);
        VBK_REG=VBK_TILES;
        terminal_dma(terminal_map_dma,0x9800u,36u);
        enable_interrupts();
    }else terminal_maps_cpu();
}
static void draw_terminal(uint8_t accent){
    terminal_palettes();
    VBK_REG=VBK_ATTRIBUTES;
    terminal_upload(0u,91u,terminal_patterns);
    terminal_upload(128u,ST_TERMINAL_TILES-122u,terminal_patterns+122u*16u);
    set_bkg_data(255u,1u,terminal_plaques+(uint16_t)accent*16u);
    terminal_finish(terminal_patterns+91u*16u);
}
