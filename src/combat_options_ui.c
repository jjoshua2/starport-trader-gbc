/* Combat settings share bank 18 with the console artwork. This leaves
 * room for the profile codec in bank 7 even on compact cartridges.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 18
#include <gb/gb.h>
#include <gb/cgb.h>
#include "approach.h"
#include <gbdk/console.h>
#include <stdio.h>
#include "encounter_ui.h"
#include "audio.h"
#include "ui_colors.h"
#include "ui_controls.h"
#include "console_art.h"

/* Dedicated combat settings screen; independent of career content. */
static uint8_t combat_cursor;
static void combat_focus(uint8_t cursor,uint8_t selected){
    /* The hull marker owns the last five cells of row 6, even when its
     * label is selected. Keep that bank-1 artwork and its attributes. */
    fill_bkg_rect_attributes(0u,4u+cursor,cursor==2u?15u:20u,1u,
        selected?ST_UI_HEADING:0u);
    if(!selected && cursor>=3u)
        fill_bkg_rect_attributes(cursor==4u?12u:14u,4u+cursor,3u,1u,ST_UI_INFO);
    VBK_REG=VBK_TILES;
}
static void move_combat_cursor(uint8_t previous){
    VBK_REG=VBK_TILES;
    set_bkg_tile_xy(0u,4u+previous,0u);
    set_bkg_tile_xy(0u,4u+combat_cursor,'>'-' ');
    combat_focus(previous,0u);
    combat_focus(combat_cursor,1u);
}
static uint8_t preset_index(const STGame *g){
    uint16_t speed=g->preferences&ST_PREF_SPEED_MASK;
    if(!g->combat_options && !speed)return 1u;
    if(g->combat_options==ST_COMBAT_HULL_50 && speed==ST_PREF_SPEED_SLOW)return 0u;
    if(g->combat_options==(ST_COMBAT_HULL_15|ST_COMBAT_NO_SHIELD_STOP|ST_COMBAT_NO_HEAVY_STOP) &&
       speed==ST_PREF_SPEED_FAST)return 2u;
    return 3u;
}
void st_combat_options_begin(void) ST_GAME_BANKED {combat_cursor=0u;}
void st_draw_combat_options(const STGame *g) ST_GAME_BANKED {
    static const char *const presets[]={"Cautious","Balanced","Aggressive","Custom"};
    uint16_t speed=g->preferences&ST_PREF_SPEED_MASK;
    uint8_t i;
    st_console_heading(0u,ST_HEAD_COMBAT);
    gotoxy(0,1);printf("Manual: A one round");
    gotoxy(0,2);printf("U/D Pick  L/R Change");
    st_ui_color_row(2u,ST_UI_INFO);
    st_panel(ST_INTERCEPT,3u);
    for(i=0u;i<6u;i++){
        gotoxy(0,4u+i);putchar(i==combat_cursor?'>':' ');
        switch(i){
            case 0:printf("Preset: %s",presets[preset_index(g)]);break;
            case 1:printf("Speed: %s",speed==ST_PREF_SPEED_FAST?"Fast":speed==ST_PREF_SPEED_SLOW?"Slow":"Medium");break;
            case 2:printf("Hull stop: %u%%",(unsigned)st_game_auto_hull_percent(g));break;
            case 3:printf("Shield down: %s",g->combat_options&ST_COMBAT_NO_SHIELD_STOP?"OFF":"ON");break;
            case 4:printf("Heavy hit: %s",g->combat_options&ST_COMBAT_NO_HEAVY_STOP?"OFF":"ON");break;
            case 5:printf("Auto combat: %s",g->preferences&ST_PREF_CONTINUOUS?"ON":"OFF");break;
        }
        if(i==combat_cursor)st_ui_color_row(4u+i,ST_UI_HEADING);
        else if(i>=3u){
            uint8_t x=i==4u?12u:14u;
            fill_bkg_rect_attributes(x,4u+i,3u,1u,ST_UI_INFO);
        }
        VBK_REG=VBK_TILES;
    }
    st_hull_mark(st_game_auto_hull_percent(g));
    st_console_rule(10u,ST_UI_CAUTION);
    st_ui_color_row(12u,ST_UI_CAUTION);
    gotoxy(0,11);printf("Heavy hit: 25%% max");
    gotoxy(0,12);printf("A hit can kill you.");
    gotoxy(0,13);printf("Hold Right: Fast");
    gotoxy(0,14);printf("Release: Set speed");
    gotoxy(0,15);printf("Other keys: Stop");
    gotoxy(0,16);printf("Select: Guide");
    st_ui_color_row(16u,ST_UI_INFO);
    st_ui_action_footer(ST_CTL_CHANGE,ST_CTL_BACK,7u);
}
uint8_t st_combat_options_key(STGame *g,uint8_t key) ST_GAME_BANKED {
    uint8_t previous=combat_cursor,forward=(uint8_t)!(key&J_LEFT);
    if(key&J_B)return ST_COMBAT_OPTIONS_BACK;
    if(key&J_SELECT)return ST_COMBAT_OPTIONS_GUIDE;
    if(key&J_UP)combat_cursor=combat_cursor?combat_cursor-1u:5u;
    else if(key&J_DOWN)combat_cursor=(uint8_t)((combat_cursor+1u)%6u);
    else if(key&(J_A|J_LEFT|J_RIGHT)){
        if(combat_cursor==0u){
            uint8_t p=preset_index(g);
            st_game_combat_preset(g,p==3u?1u:forward?(uint8_t)((p+1u)%3u):(p?p-1u:2u));
        }else if(combat_cursor==1u)st_game_cycle_auto_speed(g,forward);
        else if(combat_cursor==2u){
            uint8_t v=g->combat_options&ST_COMBAT_HULL_MASK;
            /* 15,25,35,50 in display order. */
            static const uint8_t next[]={3u,2u,0u,1u},prev[]={2u,3u,1u,0u};
            g->combat_options=(uint8_t)((g->combat_options&~ST_COMBAT_HULL_MASK)|(forward?next[v]:prev[v]));
        }else if(combat_cursor==3u || combat_cursor==4u){
            uint8_t mask=combat_cursor==3u?ST_COMBAT_NO_SHIELD_STOP:ST_COMBAT_NO_HEAVY_STOP;
            g->combat_options^=mask;
            st_audio_play((g->combat_options&mask)?ST_AUDIO_SWITCH_OFF:ST_AUDIO_SWITCH_ON);
        }else{
            g->preferences^=ST_PREF_CONTINUOUS;
            st_audio_play((g->preferences&ST_PREF_CONTINUOUS)?ST_AUDIO_SWITCH_ON:ST_AUDIO_SWITCH_OFF);
        }
        return ST_COMBAT_OPTIONS_CHANGED;
    }
    if(key==J_UP || key==J_DOWN){
        move_combat_cursor(previous);
        return ST_COMBAT_OPTIONS_RENDERED;
    }
    return ST_COMBAT_OPTIONS_REDRAW;
}
