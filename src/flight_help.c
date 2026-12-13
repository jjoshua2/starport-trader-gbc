/* Read-only controller guide and entry to isolated practice.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 14
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "port_ui.h"
#include "audio.h"
#include "cinematic.h"
#include "encounter_ui.h"
#include "flight_practice.h"
#include "ui_colors.h"
#include "approach.h"
#include "ui_controls.h"
#include "console_art.h"
#include "story_frame.h"
#ifdef ST_STORY_MEDIUM_HEADINGS
#include "ui_font.h"
#endif

/* Read-only, replayable guide. Settings remain on page zero; lessons
 * never advance time, generate RNG or change a career. */
static uint8_t help_page,help_combat;
#define ST_GUIDE_LAST 5u
#define ST_HELP_CREDITS 7u

/* Page-local original 16x8 lesson emblems in VRAM bank 1, tiles 0..9.
 * The bright emblem denotes the current page, never completion or progress
 * saved to a career. Other screens own/reload their own art. */
static const uint8_t academy_badges[160]={
    /* Voyage: ship and world */
    0x00,0x00,0x10,0x10,0x18,0x18,0x38,0x3c,0x7e,0x7e,0x00,0x1c,0x14,0x00,0x00,0x00,
    0x00,0x00,0x38,0x00,0x44,0x38,0xba,0x7c,0xb2,0x7c,0x44,0x38,0x38,0x00,0x00,0x00,
    /* Trade: crate and credits */
    0x00,0x00,0x3f,0x00,0x41,0x3e,0x5d,0x3e,0x55,0x3e,0x5d,0x3e,0x7f,0x00,0x00,0x00,
    0x00,0x00,0x0c,0x0c,0x32,0x1e,0x63,0x3e,0x67,0x3e,0x3e,0x1c,0x1c,0x00,0x00,0x00,
    /* Combat: shield and laser */
    0x00,0x00,0x3e,0x00,0x5d,0x3e,0x5d,0x3e,0x5d,0x3e,0x2a,0x1c,0x14,0x08,0x08,0x00,
    0x00,0x00,0x02,0x02,0x04,0x06,0x08,0x0c,0x30,0x38,0x40,0x60,0x40,0xc0,0x00,0x00,
    /* Auto combat: double thrust chevrons */
    0x00,0x00,0x10,0x30,0x08,0x18,0x04,0x0c,0x02,0x06,0x04,0x0c,0x08,0x18,0x10,0x30,
    0x00,0x00,0x40,0xc0,0x20,0x60,0x10,0x30,0x08,0x18,0x10,0x30,0x20,0x60,0x40,0xc0,
    /* Persistence: cartridge */
    0x00,0x00,0x1f,0x00,0x2f,0x1f,0x2f,0x1d,0x2f,0x1f,0x2f,0x10,0x27,0x1f,0x1f,0x00,
    0x00,0x00,0xe0,0x00,0xd0,0xe0,0xd0,0xe0,0xd0,0xe0,0xd0,0x20,0x90,0xe0,0xe0,0x00,
};
static const palette_color_t academy_paper[4]={
    RGB(1,4,9),RGB(8,14,20),RGB(19,23,25),RGB(31,29,22)
};
static const palette_color_t academy_inks[2][4]={
    {RGB(1,4,9),RGB(5,10,16),RGB(11,16,22),RGB(17,22,26)},
    {RGB(1,4,9),RGB(5,15,20),RGB(13,25,29),RGB(28,31,28)}
};
static void lesson_strip(uint8_t page){
    uint8_t i,x;
    set_bkg_palette(6u,2u,academy_inks[0]);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,10u,academy_badges);
    VBK_REG=VBK_TILES;
    for(i=0u;i<ST_GUIDE_LAST;i++){
        x=(uint8_t)(1u+i*4u);
        set_bkg_tile_xy(x,1u,(uint8_t)(i*2u));
        set_bkg_tile_xy(x+1u,1u,(uint8_t)(i*2u+1u));
        fill_bkg_rect_attributes(x,1u,2u,1u,page==i+1u?0x0fu:0x0eu);
        VBK_REG=VBK_TILES;
    }
}
static const char *const guide_title[ST_GUIDE_LAST]={
    "1. FIRST VOYAGE","2. TRADE & EQUIP","3. COMBAT BASICS","4. AUTO COMBAT","5. SAVE & EXPLORE"
};
/* Twelve lines within the 18-cell narrative panel, same guide rules. */
static const char *const guide_text[ST_GUIDE_LAST][12]={
    {"Start at a port.","Use D-pad and A.","LEFT opens market.","RIGHT opens map.","SEL: port report","Pick a near world","within fuel range.","A: inspect route","A again to warp.","Keep fuel and cash","for the next trip.",""},
    {"Buy low; sell high","L/R: buy or sell","A: choose quantity","SELECT: max or one","Check cash & bays.","Profit=sale-cost","Shipyard fuel/gear","Bank: escape pod","Debt has interest.","Keep cash for fees","Law takes Blasters","and Alien Crystals"},
    {"UP/DN: pick action","A: confirm action","SELECT: attack","B: pass or flee","if offered.","Check hull & gear.","Dangerous choices","may need confirm.","A hit can destroy","weak ships at once","Retreat can fail.",""},
    {"Port: SELECT, UP","Auto combat option","A: toggle ON / OFF","SEL: safety opts","Fast 0.25s/round","Medium 0.50s/round","Slow 0.75s/round","Hold RIGHT: Fast","Release: set speed","B/other key: stop","A: one round only","No undo on reveal"},
    {"Port START: save","Docked: hold 2 sec","START to exit","Arrival auto-save","Idle trades save.","Power off in space","may lose progress.","Death is permanent","unless a pod saves","Quest log / map Q","Aim to buy a moon","then reach Utopia."}
};
void st_flight_help_begin(uint8_t combat) __banked {
    st_practice_end();
    help_combat=combat;
    help_page=combat?6u:0u;
    if(combat)st_combat_options_begin();
}
uint8_t st_flight_help_key(STGame *g,uint8_t key) __banked {
    if(help_page==ST_HELP_CREDITS){
        if(key & (J_B|J_LEFT))help_page=0u;
        return ST_FLIGHT_HELP_REDRAW;
    }
    if(help_page==6u){
        uint8_t result=st_combat_options_key(g,key);
        if(result==ST_COMBAT_OPTIONS_GUIDE){help_page=4u;return ST_FLIGHT_HELP_REDRAW;}
        if(result==ST_COMBAT_OPTIONS_RENDERED)return ST_FLIGHT_HELP_RENDERED;
        return result;
    }
    if((key&J_DOWN) && !(key&J_B)){st_practice_begin();return ST_FLIGHT_HELP_REDRAW;}
    if(key&J_B){if(help_combat){help_page=6u;return ST_FLIGHT_HELP_REDRAW;}return ST_FLIGHT_HELP_BACK;}
    if(key&J_LEFT){if(help_page)--help_page;}
    else if((key&J_RIGHT) || (help_page && (key&J_A))){
        if(help_page==ST_GUIDE_LAST){if(help_combat){help_page=6u;return ST_FLIGHT_HELP_REDRAW;}return ST_FLIGHT_HELP_BACK;}
        ++help_page;
    }else if(!help_page && (key&J_START)){
        help_page=ST_HELP_CREDITS;
    }else if(!help_page && (key&J_A)){
        st_cinematic_toggle_motion();st_save_cartridge_options();
        st_audio_play(st_cinematic_reduced_motion()?ST_AUDIO_SWITCH_ON:ST_AUDIO_SWITCH_OFF);
    }else if(!help_page && (key&J_SELECT)){
        st_audio_set_music(!st_audio_music_enabled());st_save_cartridge_options();
        st_audio_play(st_audio_music_enabled()?ST_AUDIO_SWITCH_ON:ST_AUDIO_SWITCH_OFF);
    }
    return ST_FLIGHT_HELP_REDRAW;
}
void st_draw_flight_help(const STGame *g) __banked {
    uint8_t i;
    if(st_practice_draw())return;
    set_bkg_palette(0u,1u,academy_paper);
    st_ui_colors_begin(1u);
    st_ui_color_row(0u,ST_UI_HEADING);
    st_ui_color_row(17u,ST_UI_INFO);
    if(help_page==6u){st_draw_combat_options(g);return;}
    if(help_page==ST_HELP_CREDITS){
        st_console_heading(0u,ST_HEAD_CREDITS);
        st_sunset(1u);
        gotoxy(2,5);printf("STARPORT TRADER");
        gotoxy(3,6);printf("Based on Space");
        gotoxy(1,7);printf("Trader, Palm 1.2.2");
        gotoxy(3,8);printf("(C) 2000-2005");
        gotoxy(3,9);printf("Pieter Spronck");
        gotoxy(1,10);printf("GBC art and music:");
        gotoxy(1,11);printf("port contributors");
        gotoxy(2,12);printf("GPL-2.0-or-later");
        gotoxy(4,13);printf("No warranty.");
        gotoxy(2,14);printf("Source with ROM.");
        gotoxy(2,15);printf("Built with GBDK");
        gotoxy(5,16);printf("Left: Back");
        st_ui_color_row(5u,ST_UI_HEADING);
        st_ui_color_row(9u,ST_UI_INFO);
        st_ui_color_row(11u,ST_UI_INFO);
        st_ui_color_row(12u,ST_UI_CAUTION);
        st_ui_color_row(16u,ST_UI_INFO);
        st_ui_action_footer(ST_CTL_NONE,ST_CTL_BACK,3u);
        return;
    }
    if(help_page){
        gotoxy(0,0);printf("FLIGHT ACADEMY %u/5",(unsigned)help_page);
        lesson_strip(help_page);
        st_ui_color_row(2u,ST_UI_HEADING);
#ifdef ST_STORY_MEDIUM_HEADINGS
        {
            char title[21];
            const char *src=guide_title[help_page-1u];
            uint8_t n=0u;
            while(n<20u && *src)title[n++]=*src++;
            title[n]=0;
            st_ui_story_heading_ram(2u,title,ST_UI_HEADING);
        }
#else
        gotoxy(0,2);printf("%s",guide_title[help_page-1u]);
#endif
        gotoxy(0,3);printf("L: Prev Dn: Practice");
        st_ui_color_row(3u,ST_UI_INFO);
        st_story_frame(4u,15u,16u);
        for(i=0u;i<12u;i++){
            gotoxy(1u,4u+i);printf("%s",guide_text[help_page-1u][i]);
        }
        st_ui_action_footer(help_page==ST_GUIDE_LAST?ST_CTL_DONE:ST_CTL_NEXT,ST_CTL_BACK,3u);
        return;
    }
    st_console_heading(0u,ST_HEAD_CONTROLS);
    lesson_strip(0u);
    gotoxy(0, 2); printf("D-PAD   MOVE / EDIT");
    gotoxy(0, 3); printf("A       OPEN / ACT");
    gotoxy(0, 4); printf("B       BACK / FLEE");
    gotoxy(0, 5); printf("START   SAVE");
    gotoxy(0, 6); printf("SELECT  CONTEXT");
    gotoxy(0, 7); printf("Port L/R: market/map");
    gotoxy(0, 8); printf("Port SELECT: report");
    gotoxy(0, 9); printf("Market L/R: buy/sell");
    gotoxy(0, 10); printf("Port B: local map");
    gotoxy(0, 11); printf("Right: Flight guide");
    gotoxy(0, 12); printf("Start: Credits");
    gotoxy(0, 13); printf("Reduced motion: %s",
                          st_cinematic_reduced_motion() ? "ON" : "OFF");
    gotoxy(0, 14); printf("Select: Music %s", st_audio_music_enabled() ? "ON" : "OFF");
    gotoxy(0, 15); printf("A toggles motion");
    gotoxy(0, 16); printf("Down: Practice");
    st_ui_action_footer(ST_CTL_TOGGLE,ST_CTL_BACK,3u);
    set_bkg_tile_xy(0u,3u,ST_CTL_A_TILE);
    set_bkg_tile_xy(0u,4u,ST_CTL_B_TILE);
    fill_bkg_rect_attributes(0u,2u,6u,5u,ST_UI_INFO);
    st_panel(ST_BUTTONS,2u);
    fill_bkg_rect_attributes(0u,7u,20u,4u,ST_UI_INFO);
    VBK_REG=VBK_TILES;
    st_ui_color_row(11u,ST_UI_HEADING);
    st_ui_color_row(13u,ST_UI_INFO);
    st_ui_color_row(14u,ST_UI_INFO);
    fill_bkg_rect_attributes(16u,13u,3u,1u,st_cinematic_reduced_motion()?ST_UI_GOOD:ST_UI_CAUTION);
    fill_bkg_rect_attributes(14u,14u,3u,1u,st_audio_music_enabled()?ST_UI_GOOD:ST_UI_CAUTION);
    VBK_REG=VBK_TILES;
    st_ui_color_row(16u,ST_UI_HEADING);
}

