#ifndef ST_UI_FONT_H
#define ST_UI_FONT_H
#include <stdint.h>
void st_load_ui_font(void) __banked;
#define ST_UI_EMPHASIS_BASE 128u
void st_ui_emphasis_load(void) __banked;
void st_ui_load_uppercase(void) __banked;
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

void st_ui_heading_caps(uint8_t x,uint8_t row,uint8_t length,uint8_t role) __banked;
/* Bank hall reserves VRAM bank 1 tiles 0..93 for scene/rails.
 * Medium text is explicitly remapped into a disjoint tile range. */
#define ST_BANK_MEDIUM_FIRST 96u
#define ST_BANK_MEDIUM_SPACE 122u
#ifdef ST_BANK_MEDIUM_HEADINGS
void st_ui_load_bank_medium_caps(void) __banked;
#endif
#ifdef ST_STORY_MEDIUM_HEADINGS
#define ST_STORY_MEDIUM_FIRST 200u
/* label must point to fixed memory (normally caller's stack). */
void st_ui_story_heading_ram(uint8_t row,const char *label,uint8_t role) __banked;
void st_ui_load_story_medium_caps(void) __banked;
#endif
#endif
