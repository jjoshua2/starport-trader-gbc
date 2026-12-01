#ifndef ST_UI_FONT_H
#define ST_UI_FONT_H
#include <stdint.h>
void st_load_ui_font(void) __banked;
#define ST_UI_EMPHASIS_BASE 128u
void st_ui_emphasis_load(void) __banked;
#ifdef ST_UI_FONT_PREVIEW
#include <gb/gb.h>
#include <gb/cgb.h>
/* Runs in the caller's ROM bank so literal/catalog strings remain
 * accessible. Build the exact map span in WRAM, never read live VRAM:
 * the GBC can block reads during PPU mode 3. No palette changes. */
static inline void st_ui_emphasize_text(uint8_t x,uint8_t row,const char *text){
    uint8_t tiles[20],n=0u,t;
    if(x>=20u || row>=18u)return;
    while(*text && n<20u-x){
        t=(uint8_t)*text++;
        if(t>='A' && t<='Z')tiles[n++]=ST_UI_EMPHASIS_BASE+t-'A';
        else if(t>='a' && t<='z')tiles[n++]=ST_UI_EMPHASIS_BASE+26u+t-'a';
        else if(t==':')tiles[n++]=ST_UI_EMPHASIS_BASE+52u;
        else tiles[n++]=t-' ';
    }
    VBK_REG=VBK_TILES;
    if(n)set_bkg_tiles(x,row,n,1u,tiles);
}
#endif
#endif
