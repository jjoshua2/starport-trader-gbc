/* Included once per illustration in its own ROM bank. GPL-2.0-or-later. */
#include <gb/gb.h>
#include <gb/cgb.h>
#include "ending_art.h"
#include "ui_colors.h"
#ifdef ST_HOMECOMING
#include "homecoming_tiles.h"
void st_homecoming(uint8_t full) __banked {
#else
#include "fallout_tiles.h"
void st_fallout(uint8_t full) __banked {
#endif
    uint8_t height=full?18u:8u;
    uint8_t count=full?sizeof(scene_tiles)/16u:BANNER_TILES;
    st_ui_colors_claim();
    set_bkg_palette(1u,sizeof(scene_ink)/sizeof(scene_ink[0]),scene_ink[0]);
    VBK_REG=VBK_ATTRIBUTES;
    if(count>128u){
        set_bkg_data(0u,128u,scene_tiles);
        set_bkg_data(128u,count-128u,scene_tiles+2048u);
    }else set_bkg_data(0u,count,scene_tiles);
    set_bkg_tiles(0u,0u,20u,height,scene_attr);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,0u,20u,height,scene_map);
}

#ifdef ST_ACHIEVEMENT_REVIEW
#ifdef ST_HOMECOMING
void st_homecoming_header(void) __banked {
#else
void st_fallout_header(void) __banked {
#endif
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_tiles(0u,0u,20u,3u,scene_attr);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,0u,20u,3u,scene_map);
}
#endif
