/* Native title art, separate from the near-full combat bank.
 * Bank 64 avoids the production quest art in bank 60, the moon finale
 * in bank 59, and the proposed trade renderer in bank 63.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 64
#ifdef ST_TITLE_ART_PREVIEW
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "cinematic.h"
#include "ui_colors.h"
#include "approach.h"
#include "ui_controls.h"
#include "console_art.h"
#include "save_codec.h"
#include "sram_gb.h"
#include "title_art_tiles.h"
#define SPACE RGB(2,4,10)
static const palette_color_t mural_palettes[6][4] = {
    {SPACE, RGB(5,10,20), RGB(13,20,28), RGB(26,28,31)},
    {SPACE, RGB(13,10,22), RGB(25,18,10), RGB(31,28,18)},
    {SPACE, RGB(3,10,16), RGB(5,20,23), RGB(16,29,28)},
    {SPACE, RGB(9,5,4), RGB(19,11,7), RGB(28,18,12)},
    {SPACE, RGB(6,9,18), RGB(11,18,24), RGB(28,22,13)},
    {SPACE, RGB(6,9,18), RGB(11,18,24), RGB(28,22,13)},
};

/* Gold highlight over the wordmark and both prompts. Original flip
 * bits and current save-dependent prompt attributes are restored. */
static const palette_color_t title_glint[4]={
    SPACE,RGB(19,14,11),RGB(31,26,16),RGB(31,31,25)
};
/* Main prompt stays readable at rest but its white-gold glint is
 * markedly brighter than the secondary prompt. Only the splash uses 0.
 * The normal draw path restores palette 0 on leaving the title. */
static const palette_color_t title_primary[4]={
    SPACE,RGB(13,10,22),RGB(25,18,10),RGB(24,17,7)
};
/* Landing apron palette 5, exactly matching its first three colors.
 * Only the tiny light pixels dim. No geometry or whole tiles flash. */
static const palette_color_t title_lamp_dim[4]={
    SPACE,RGB(6,9,18),RGB(11,18,24),RGB(17,13,9)
};
static uint8_t title_glint_col,title_prompt,title_moon_phase,title_lamp_mask,title_lamp_phase;
static void title_lamps_tick(void){
    static const uint8_t masks[8]={0x04u,0x42u,0x10u,0x81u,0x08u,0x24u,0x02u,0x90u};
    uint8_t mask=masks[title_lamp_phase],changed=mask^title_lamp_mask,i,col,attr;
    title_lamp_phase=(title_lamp_phase+1u)&7u;
    VBK_REG=VBK_ATTRIBUTES;
    for(i=0u;i<ST_TITLE_LAMP_COUNT;i++)if(changed&(1u<<i)){
        col=title_lamp_cols[i];
        attr=title_attrs[300u+col];
        if(mask&(1u<<i))attr=(attr&0xf8u)|7u;
        set_bkg_tiles(col,15u,1u,1u,&attr);
    }
    VBK_REG=VBK_TILES;
    title_lamp_mask=mask;
}
static void title_glint_column(uint8_t col,uint8_t bright){
    uint8_t row,attr,span[5];
    if(col>=20u)return;
    for(row=0u;row<5u;row++){
        attr=title_attrs[(uint16_t)(row+1u)*20u+col];
        span[row]=bright?((attr&0xf8u)|6u):attr;
    }
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_tiles(col,1u,1u,5u,span);
    attr=title_prompt_attrs[(uint8_t)(20u*title_prompt)+col];
    span[0]=bright?((attr&0xf8u)|6u):attr;
    attr=title_attrs[340u+col];
    span[1]=bright?((attr&0xf8u)|6u):attr;
    set_bkg_tiles(col,16u,1u,2u,span);
    VBK_REG=VBK_TILES;
}
/* A short trail crosses the empty sky beside the slot label. OBJ 14
 * is outside the freighter and exhaust. No mural or font tiles change. */
static void shooting_star(uint8_t frame){
    static const palette_color_t sky[]={0,0,RGB(10,16,23),RGB(23,26,27)};
    static const uint8_t trail[16]={0,0,0,0,0,0,0,0x0e,0x10,0x70};
    if(frame==80u){
        VBK_REG=VBK_ATTRIBUTES;
        set_sprite_data(0u,1u,trail);
        VBK_REG=VBK_TILES;
        set_sprite_palette(5u,1u,sky);
        set_sprite_tile(14u,0u);
        set_sprite_prop(14u,S_BANK|5u);
    }
    if(frame>=80u && frame<120u)move_sprite(14u,52u-(frame-80u),14u+((frame-80u)>>2u));
    if(frame==120u)hide_sprite(14u);
}
void st_title_art_glint(uint8_t frame) __banked {
    uint8_t col;
    shooting_star(frame);
    /* 20 visible columns plus four offscreen steps. 0.53s rest
     * instead of 1.6s; no wait, and prompt and title sweep together. */
    if(!(frame&7u)){
        col=(title_glint_col>=23u)?0u:title_glint_col+1u;
        title_glint_column(title_glint_col,0u);
        if(title_glint_col<20u)title_glint_column(title_glint_col+1u,0u);
        title_glint_column(col,1u);
        if(col<20u)title_glint_column(col+1u,1u);
        title_glint_col=col;
    }
    if((frame&15u)==4u)title_lamps_tick();
    /* Sixteen spherical longitude phases. Only the reserved moon cells
     * receive new 2bpp patterns; fixed illumination, limb and ring. */
    if(!(frame&31u)){
        title_moon_phase=(title_moon_phase+1u)&(ST_TITLE_MOON_PHASES-1u);
        VBK_REG=VBK_ATTRIBUTES;
        set_bkg_data(ST_TITLE_MOON_FIRST,ST_TITLE_MOON_COUNT,
            title_moon_patterns+(uint16_t)title_moon_phase*ST_TITLE_MOON_COUNT*16u);
        VBK_REG=VBK_TILES;
    }
}
void st_title_art_paint(uint8_t prompt) __banked {
#ifndef ST_UI_FONT_PREVIEW
    /* Lazy console font initialization clears the map. Do it before
     * painting the mural, so the later slot cue cannot erase the art. */
    VBK_REG=VBK_TILES;
    setchar(' ');
    VBK_REG=VBK_TILES;
#endif
    set_bkg_palette(1u,6u,mural_palettes[0]);
    set_bkg_tiles(0u,0u,20u,18u,title_tiles);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,sizeof(title_patterns)/16u,title_patterns);
    set_bkg_tiles(0u,0u,20u,18u,title_attrs);
    VBK_REG=VBK_TILES;
    set_bkg_palette(0u,1u,title_primary);
    set_bkg_palette(6u,1u,title_glint);
    set_bkg_palette(7u,1u,title_lamp_dim);
    title_lamp_mask=title_lamp_phase=0u;
    title_glint_col=23u;
    title_moon_phase=0u;
    if(prompt>3u)prompt=0u;
    title_prompt=prompt;
    set_bkg_tiles(0u,16u,20u,1u,title_prompt_tiles+(uint8_t)(20u*prompt));
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_tiles(0u,16u,20u,1u,title_prompt_attrs+(uint8_t)(20u*prompt));
    VBK_REG=VBK_TILES;
    /* The top-row center is clear of scenery and all animation updates.
     * Use the bank-0 font with the existing blue-white sky palette. */
    gotoxy(7u,0u);printf("SLOT %u",(unsigned)(st_sram_selected_slot()+1u));
#ifdef ST_ACHIEVEMENT_REVIEW
    gotoxy(14u,0u);printf("UP/DN");
    fill_bkg_rect_attributes(14u,0u,5u,1u,1u);
#endif
    fill_bkg_rect_attributes(7u,0u,6u,1u,1u);
    VBK_REG=VBK_TILES;
}
/* Read only the selected record while drawing the menu, never during
 * splash animation or resume. A full-width name cannot wrap the console,
 * and an empty/failed slot always erases the previous captain's row. */
static void title_captain(uint8_t status,uint8_t failed,uint8_t slot){
    char name[ST_SCORE_MAX_NAME+1u];
    uint16_t days;
    uint8_t row[20]={0},i;
    if(status && !failed && st_sram_slot_summary(slot-1u,name,&days)!=ST_SAVE_EMPTY){
        for(i=0u;i<20u && name[i];i++){
            uint8_t c=(uint8_t)name[i];
            row[i]=(uint8_t)((c>=' ' && c<='~'?c:'?')-' ');
        }
    }
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,2u,20u,1u,row);
    st_ui_color_row(2u,ST_UI_INFO);
}
/* Secondary navigation uses familiar shortcuts; the active career is
 * never replaced without the original explicit confirmation. */
void st_draw_title_menu(uint8_t status,uint8_t failed,uint8_t slot,uint8_t sound) __banked {
    st_ui_colors_begin(1u);
    st_console_heading(1u,ST_HEAD_MENU);
    st_ui_color_row(1u,ST_UI_HEADING);
    title_captain(status,failed,slot);
    gotoxy(1u,3u);printf("Active slot: %u",(unsigned)slot);
    gotoxy(1u,5u);printf("START: NEW GAME");
    gotoxy(1u,7u);printf(failed?"SAVE UNREADABLE":status==ST_SAVE_RESULT?"  LAST RESULT":status?"  CONTINUE":"No saved career");
#ifdef ST_ACHIEVEMENT_REVIEW
    gotoxy(1u,4u);printf("SELECT: COMMANDER");
    gotoxy(1u,6u);printf("UP: CAREER SLOTS");
    gotoxy(1u,8u);printf("DOWN: RECORDS");
    gotoxy(3u,9u);printf("Then SELECT for");
    gotoxy(3u,10u);printf("Achievements");
    st_ui_color_row(9u,ST_UI_INFO);
    st_ui_color_row(10u,ST_UI_INFO);
#else
    gotoxy(1u,8u);printf("SELECT: COMMANDER");
    gotoxy(1u,9u);printf("UP: CAREER SLOTS");
    gotoxy(1u,10u);printf("DOWN: RANKINGS");
#endif
    gotoxy(1u,11u);printf("RIGHT: HOW TO PLAY");
    gotoxy(1u,12u);printf(sound?"  SOUND ON":"  SOUND OFF");
    gotoxy(1u,17u);printf("LEFT: TITLE");
    st_ui_load_caps();
    if(status && !failed)set_bkg_tile_xy(1u,7u,ST_CTL_A_TILE);
    set_bkg_tile_xy(1u,12u,ST_CTL_B_TILE);
    st_ui_color_row(3u,ST_UI_INFO);
    st_ui_color_row(5u,ST_UI_HEADING);
    st_ui_color_row(7u,failed?ST_UI_DANGER:status?ST_UI_GOOD:ST_UI_INFO);
    st_ui_color_row(12u,ST_UI_CAUTION);
    st_sunset(13u);
    st_ui_color_row(17u,ST_UI_INFO);
}
#endif
