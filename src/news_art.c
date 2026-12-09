/* Original native newspaper illustrations; bank-1 tiles 0..29 only.
 * Screen-local assets; ordinary console glyphs in bank 0 are untouched.
 * GPL-2.0-or-later. */
#pragma bank 31
#include <gb/gb.h>
#include <gb/cgb.h>
#include "news_art.h"
#include "news_art_tiles.h"
#include "cinematic.h"
#include "audio.h"
static const palette_color_t photo_ink[4][4]={
    {RGB(31,30,25),RGB(14,22,25),RGB(24,19,11),RGB(2,4,10)},
    {RGB(31,30,25),RGB(10,16,25),RGB(18,24,28),RGB(2,4,10)},
    {RGB(31,30,25),RGB(16,22,25),RGB(15,23,12),RGB(2,4,10)},
    {RGB(31,30,25),RGB(15,20,24),RGB(24,17,13),RGB(2,4,10)}
};
void st_news_art(uint8_t kind,uint8_t row) ST_GAME_BANKED {
    uint8_t i,tiles[30];
    if(kind>=ST_NEWS_CUTS || row>13u)return;
    for(i=0;i<30u;++i)tiles[i]=i;
    set_bkg_palette(3u,1u,photo_ink[kind<4u?kind:(kind-4u)/4u]);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,30u,news_cuts[kind]);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(5u,row,10u,3u,tiles);
    fill_bkg_rect_attributes(5u,row,10u,3u,11u);
    VBK_REG=VBK_TILES;
}
/* Four-color triangular corner of a turning paper. Three expanding
 * diagonal stages, each held one VBlank. No persistent buffer, no
 * display blanking, no animation for reduced motion or D-pad browsing. */
static const palette_color_t fold_ink[4]={
    RGB(31,30,25),RGB(24,23,19),RGB(12,14,19),RGB(2,4,10)
};
static const uint8_t fold[3u*16u]={
    1,1,3,3,7,5,15,9,31,17,63,33,127,65,255,129,
    255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
    255,0,255,0,255,0,255,0,255,0,255,0,255,0,255,0
};
void st_news_turn(void) ST_GAME_BANKED {
    uint8_t stage,i,j;
    if(st_cinematic_reduced_motion())return;
    set_bkg_palette(6u,1u,fold_ink);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(32u,3u,fold);
    VBK_REG=VBK_TILES;
    for(stage=1u;stage<=3u;++stage){
        wait_vbl_done();
        for(i=0u;i<stage;++i)for(j=0u;j<stage-i;++j){
            uint8_t x=19u-j,y=16u-i;
            set_bkg_tile_xy(x,y,(uint8_t)(i+j==stage-1u?32u:33u));
            fill_bkg_rect_attributes(x,y,1u,1u,14u);
        }
        VBK_REG=VBK_TILES;
        st_audio_tick();
    }
    wait_vbl_done();
    st_audio_tick();
}
