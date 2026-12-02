/* Native title art, separate from the near-full combat bank.
 * Bank 60 is free in the combined quest/port build; bank 59 is reserved
 * for the moon finale. SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 60
#ifdef ST_TITLE_ART_PREVIEW
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "cinematic.h"
#include "ui_colors.h"
#include "save_codec.h"
#include "title_art_tiles.h"
#define SPACE RGB(2,4,10)
static const palette_color_t mural_palettes[6][4] = {
    {SPACE, RGB(5,10,20), RGB(13,20,28), RGB(26,28,31)},
    {SPACE, RGB(13,10,22), RGB(25,18,10), RGB(31,28,18)},
    {SPACE, RGB(3,10,16), RGB(5,20,23), RGB(16,29,28)},
    {SPACE, RGB(9,7,19), RGB(17,12,26), RGB(29,20,30)},
    {SPACE, RGB(7,10,18), RGB(13,16,24), RGB(25,23,19)},
    {SPACE, RGB(6,9,18), RGB(11,18,24), RGB(28,22,13)},
};

/* Five logo rows only: a gold highlight, with original flip bits retained.
 * Background patterns, prompt, ground and all other scenes are untouched. */
static const palette_color_t title_glint[4]={
    SPACE,RGB(19,14,11),RGB(31,26,16),RGB(31,31,25)
};
static uint8_t title_glint_col;
static void title_glint_column(uint8_t col,uint8_t bright){
    uint8_t row,attr,span[5];
    if(col>=20u)return;
    for(row=0u;row<5u;row++){
        attr=title_attrs[(uint16_t)(row+1u)*20u+col];
        span[row]=bright?((attr&0xf8u)|6u):attr;
    }
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_tiles(col,1u,1u,5u,span);
    VBK_REG=VBK_TILES;
}
void st_title_art_glint(uint8_t frame) __banked {
    uint8_t col=frame>>3u;
    if(col==title_glint_col)return;
    title_glint_column(title_glint_col,0u);
    if(title_glint_col<20u)title_glint_column(title_glint_col+1u,0u);
    title_glint_column(col,1u);
    if(col<20u)title_glint_column(col+1u,1u);
    title_glint_col=col;
}
void st_title_art_paint(uint8_t prompt) __banked {
    set_bkg_palette(1u,6u,mural_palettes[0]);
    set_bkg_tiles(0u,0u,20u,18u,title_tiles);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,sizeof(title_patterns)/16u,title_patterns);
    set_bkg_tiles(0u,0u,20u,18u,title_attrs);
    VBK_REG=VBK_TILES;
    set_bkg_palette(6u,1u,title_glint);
    title_glint_col=31u;
    if(prompt>3u)prompt=0u;
    set_bkg_tiles(0u,16u,20u,1u,title_prompt_tiles+(uint8_t)(20u*prompt));
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_tiles(0u,16u,20u,1u,title_prompt_attrs+(uint8_t)(20u*prompt));
    VBK_REG=VBK_TILES;
}
/* Secondary navigation uses familiar shortcuts; the active career is
 * never replaced without the original explicit confirmation. */
void st_draw_title_menu(uint8_t status,uint8_t failed,uint8_t slot,uint8_t sound) __banked {
    st_ui_colors_begin(1u);
    gotoxy(4u,1u);printf("CAREER MENU");
    st_ui_color_row(1u,ST_UI_HEADING);
    gotoxy(1u,3u);printf("Active slot: %u",(unsigned)slot);
    gotoxy(1u,5u);printf("START: NEW GAME");
    gotoxy(1u,7u);printf(failed?"SAVE UNREADABLE":status==ST_SAVE_RESULT?"A: LAST RESULT":status?"A: CONTINUE":"No saved career");
    gotoxy(1u,9u);printf("SELECT: COMMANDER");
    gotoxy(1u,10u);printf("UP: CAREER SLOTS");
    gotoxy(1u,11u);printf("DOWN: RANKINGS");
    gotoxy(1u,12u);printf("RIGHT: GUIDE");
    gotoxy(1u,14u);printf(sound?"B: SOUND ON":"B: SOUND OFF");
    gotoxy(1u,17u);printf("LEFT: TITLE");
    st_ui_color_row(17u,ST_UI_INFO);
}
#endif
