/* Read-only controller guide and entry to isolated practice.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 14
#include <gb/gb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "port_ui.h"
#include "audio.h"
#include "cinematic.h"
#include "encounter_ui.h"
#include "flight_practice.h"

/* Read-only, replayable guide. Settings remain on page zero; lessons
 * never advance time, generate RNG or change a career. */
static uint8_t help_page,help_combat;
#define ST_GUIDE_LAST 5u
#define ST_HELP_CREDITS 7u
static const char *const guide_title[ST_GUIDE_LAST]={
    "1. FIRST VOYAGE","2. TRADE & EQUIP","3. COMBAT BASICS","4. AUTO COMBAT","5. SAVE & EXPLORE"
};
static const char *const guide_text[ST_GUIDE_LAST][12]={
    {"Start at a port.","Use D-pad and A.","LEFT opens market.","RIGHT opens map.","SELECT: port report","Pick a nearby world","within fuel range.","A: inspect route","A again to warp.","Keep fuel and cash","for the next trip.",""},
    {"Buy low, sell high.","L/R: buy or sell","A: choose quantity","SELECT: max or one","Check cash and bays.","Profit = sale - cost","Shipyard: fuel/gear.","Bank: buy escape pod","Debt costs interest.","Keep cash for fees.","Law seizes Blasters","and Alien Crystals."},
    {"UP/DOWN pick action","A: confirm action","SELECT: attack","B: pass or flee","if offered.","Check hull and gear.","Dangerous choices","may ask to confirm.","A hit can destroy","a weak ship at once.","Retreat is not sure.",""},
    {"At port: SELECT, UP","Auto combat option","A: toggle ON / OFF","SEL: safety options","Fast 0.25s/round","Medium 0.50s/round","Slow 0.75s/round","Hold RIGHT: Fast","Release: set speed","B / other key: stop","A: one round only","No undo after reveal"},
    {"START saves now.","Arrival auto-saves.","Port trades save","after idle time.","Power off in flight","may lose progress.","Death is permanent","unless a pod saves.","Port report and news","Quest log / map Q","Aim to buy a moon","then reach Utopia."}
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
        return 0u;
    }
    if(help_page==6u){
        uint8_t result=st_combat_options_key(g,key);
        if(result==3u){help_page=4u;return 0u;}
        return result;
    }
    if((key&J_DOWN) && !(key&J_B)){st_practice_begin();return 0u;}
    if(key&J_B){if(help_combat){help_page=6u;return 0u;}return 1u;}
    if(key&J_LEFT){if(help_page)--help_page;}
    else if((key&J_RIGHT) || (help_page && (key&J_A))){
        if(help_page==ST_GUIDE_LAST){if(help_combat){help_page=6u;return 0u;}return 1u;}
        ++help_page;
    }else if(!help_page && (key&J_START)){
        help_page=ST_HELP_CREDITS;
    }else if(!help_page && (key&J_A)){
        st_cinematic_toggle_motion();st_save_cartridge_options();
    }else if(!help_page && (key&J_SELECT)){
        st_audio_set_music(!st_audio_music_enabled());st_save_cartridge_options();
    }
    return 0u;
}
void st_draw_flight_help(const STGame *g) __banked {
    uint8_t i;
    if(st_practice_draw())return;
    if(help_page==6u){st_draw_combat_options(g);return;}
    if(help_page==ST_HELP_CREDITS){
        gotoxy(0,0);printf("CREDITS & LICENSE");
        gotoxy(0,2);printf("STARPORT TRADER");
        gotoxy(0,4);printf("Based on Space");
        gotoxy(0,5);printf("Trader, Palm 1.2.2");
        gotoxy(0,6);printf("(C) 2000-2005");
        gotoxy(0,7);printf("Pieter Spronck");
        gotoxy(0,9);printf("GBC art and music:");
        gotoxy(0,10);printf("port contributors");
        gotoxy(0,12);printf("GPL-2.0-or-later");
        gotoxy(0,13);printf("No warranty.");
        gotoxy(0,14);printf("Source with ROM.");
        gotoxy(0,15);printf("Built with GBDK");
        gotoxy(0,17);printf("B / LEFT: BACK");
        return;
    }
    if(help_page){
        gotoxy(0,0);printf("FLIGHT ACADEMY %u/5",(unsigned)help_page);
        gotoxy(0,2);printf("%s",guide_title[help_page-1u]);
        gotoxy(0,3);printf("DOWN: PRACTICE");
        for(i=0u;i<12u;i++){
            gotoxy(0,4u+i);printf("%s",guide_text[help_page-1u][i]);
        }
        gotoxy(0,17);printf("%s",help_page==ST_GUIDE_LAST?"L PREV A DONE B:BK":"L PREV A NEXT B:BK");
        return;
    }
    gotoxy(0, 0); printf("FLIGHT CONTROLS");
    gotoxy(0, 2); printf("D-PAD   MOVE / EDIT");
    gotoxy(0, 3); printf("A       OPEN / ACT");
    gotoxy(0, 4); printf("B       BACK / FLEE");
    gotoxy(0, 5); printf("START   SAVE");
    gotoxy(0, 6); printf("SELECT  CONTEXT");
    gotoxy(0, 7); printf("Port L/R: market/map");
    gotoxy(0, 8); printf("Port SELECT: report");
    gotoxy(0, 9); printf("Market L/R: buy/sell");
    gotoxy(0, 10); printf("Map UP/DN: target");
    gotoxy(0, 11); printf("RIGHT: FLIGHT GUIDE");
    gotoxy(0, 12); printf("START: CREDITS");
    gotoxy(0, 13); printf("Reduced motion: %s",
                          st_cinematic_reduced_motion() ? "ON" : "OFF");
    gotoxy(0, 14); printf("A: TOGGLE MOTION");
    gotoxy(0, 15); printf("SEL: MUSIC %s", st_audio_music_enabled() ? "ON" : "OFF");
    gotoxy(0, 16); printf("DOWN: PRACTICE");
    gotoxy(0, 17); printf("B: BACK");
}

