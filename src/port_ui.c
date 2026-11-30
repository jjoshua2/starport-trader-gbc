/* Starport Trader port report and control reference.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 9

#include <gb/gb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "audio.h"
#include "cinematic.h"
#include "port_ui.h"
#include "ui_colors.h"
#include "encounter_ui.h"
#include "sram_gb.h"
#include "campaign.h"
#include "cargo_quests.h"
#include "experiment.h"

/* Render in this ROM bank; never return a bank-local string pointer to
 * a caller in the Navigator bank. Longest label plus prefix is 20 cells. */
void st_draw_resource_line(uint8_t row,uint8_t resource) __banked {
    static const char *const resources[]={"Nothing special","Mineral rich","Mineral poor","Desert","Sweetwater oceans","Rich soil","Poor soil","Rich fauna","Lifeless","Weird mushrooms","Special herbs","Artistic populace","Warlike populace"};
    gotoxy(0,row);
    printf("R: %s",resource<sizeof(resources)/sizeof(resources[0])?resources[resource]:"Unknown");
}

void st_draw_port_report(const STGame *game) __banked {
    const STSystem *system = &game->galaxy.systems[game->current];
    const STWorldMarket *market = &system->market;
    const STPolitics *government = &st_politics[market->politics];
    /* Palm Global.c status/resource/size tables, in original index order.
     * The 20-column port report abbreviates only the longest status. */
    static const char *const conditions[]={"Steady","War","Plague","Drought","Boredom","Cold spell","Crop failure","Labor short"};
    static const char *const sizes[]={"Tiny","Small","Medium","Large","Huge"};
    /* Palm Global.c TechLevel and Activity tables. Keep numeric indices
     * as well as the original meaning; shorten only to fit 20 columns. */
    static const char *const tech[]={"Pre-agri.","Agricultural","Medieval","Renaissance","Early ind.","Industrial","Post-ind.","Hi-tech"};
    static const char *const activity[]={"Absent","Minimal","Few","Some","Moderate","Many","Abundant","Swarms"};
    uint8_t good;
    uint8_t stocked = 0u;

    for (good = 0; good < ST_GOODS; ++good) {
        if (game->buy_price[good] && system->stock[good]) ++stocked;
    }

    gotoxy(0, 3); printf("PORT REPORT");
    gotoxy(0, 4); printf("%s", government->name);
    gotoxy(0, 5); printf("Size: %s", sizes[market->size]);
    gotoxy(0, 6); printf("Tech %u: %s",(unsigned)market->tech,tech[market->tech]);
    gotoxy(0, 7); printf("L CREW  UP OPTIONS");
    gotoxy(0, 8); printf("Market: %s", conditions[market->status]);
    st_draw_resource_line(9u,market->resource);
    gotoxy(0, 10);
    if(game->experiment_news & ST_EX_NEWS_RIP)printf("Warp redirected!");
    else if(game->experiment_news & ST_EX_NEWS_FAILURE)printf("Experiment failed!");
    else if(game->experiment_news & ST_EX_NEWS_JUMP)printf("Singularity used");
    else switch(game->cargo_quests.notice){
        case ST_CARGO_NOTICE_REACTOR:printf("Reactor uses fuel");break;
        case ST_CARGO_NOTICE_DANGER:printf("REACTOR DANGER!");break;
        case ST_CARGO_NOTICE_MELTDOWN:printf("Reactor melted down");break;
        case ST_CARGO_NOTICE_FOOD:printf("Tribbles ate food");break;
        case ST_CARGO_NOTICE_CRYSTALS:printf("Tribbles ate crystal");break;
        case ST_CARGO_NOTICE_RADIATION:printf("Tribbles irradiated");break;
        case ST_CARGO_NOTICE_OG:printf("Og: Lightning Shield");break;
        default:if(game->debt>=75000UL)printf("DEBT WARNING");
            else if((game->preferences&ST_PREF_LOAN_REMIND) && game->debt && game->days && game->days%5u==0u)printf("Loan payment due");break;
    }
    gotoxy(0, 11); printf("Police %u: %s",(unsigned)government->police,activity[government->police]);
    gotoxy(0, 12); printf("Pirates %u: %s",(unsigned)government->pirates,activity[government->pirates]);
    gotoxy(0, 13); printf("Goods in stock: %u", (unsigned)stocked);
    gotoxy(0, 14); printf("%s Blasters", government->blasters_ok ? "OK:" : "Ban:");
    gotoxy(0, 15); printf("%s Alien Crystals", government->crystals_ok ? "OK:" : "Ban:");
    gotoxy(0, 16); printf("%s",st_campaign_event(game) ? "A SPECIAL R QUESTS" : "RIGHT: QUEST LOG");
    gotoxy(0, 17); printf("SEL NEWS  B BACK");

    st_ui_colors_begin(1u);
    st_ui_color_row(3u,ST_UI_HEADING);
    st_ui_color_row(6u,ST_UI_INFO);
    if(market->status)st_ui_color_row(8u,ST_UI_CAUTION);
    st_ui_color_row(11u,ST_UI_INFO); /* Police presence is not intrinsically hostile. */
    st_ui_color_row(12u,government->pirates>=5u?ST_UI_DANGER:government->pirates?ST_UI_CAUTION:ST_UI_GOOD);
    st_ui_color_row(14u,government->blasters_ok?ST_UI_GOOD:ST_UI_DANGER);
    st_ui_color_row(15u,government->crystals_ok?ST_UI_GOOD:ST_UI_DANGER);
}

void st_restore_cartridge_options(void) __banked {
    uint8_t flags=st_sram_load_settings();
    st_audio_set_enabled((uint8_t)(flags&ST_SETTINGS_SOUND));
    st_audio_set_music((uint8_t)(flags&ST_SETTINGS_MUSIC));
    if((!!(flags&ST_SETTINGS_REDUCED_MOTION))!=st_cinematic_reduced_motion())
        st_cinematic_toggle_motion();
}
void st_save_cartridge_options(void) __banked {
    uint8_t flags=0u;
    if(st_audio_enabled())flags|=ST_SETTINGS_SOUND;
    if(st_audio_music_enabled())flags|=ST_SETTINGS_MUSIC;
    if(st_cinematic_reduced_motion())flags|=ST_SETTINGS_REDUCED_MOTION;
    st_sram_save_settings(flags);
}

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
    {"Buy low, sell high.","L/R: buy or sell","A: choose quantity","SELECT: max or one","Check your credits","and free cargo bays.","Shipyard: buy fuel,","repair and equip.","An escape pod can","save your captain.","Debt costs interest.",""},
    {"UP/DOWN pick action","A: confirm action","SELECT: attack","B: pass or flee","if offered.","Check hull and gear.","Dangerous choices","may ask to confirm.","A hit can destroy","a weak ship at once.","Retreat is not sure.",""},
    {"At port: SELECT, UP","Auto combat option","A: toggle ON / OFF","SEL: safety options","Fast 0.25s/round","Medium 0.50s/round","Slow 0.75s/round","Hold RIGHT: Fast","Release: set speed","B / other key: stop","A: one round only","No undo after reveal"},
    {"START saves now.","Arrival auto-saves.","Port trades save","after idle time.","Power off in flight","may lose progress.","Death is permanent","unless a pod saves.","Check port reports,","news and quest log.","Aim to buy a moon","then reach Utopia."}
};
void st_flight_help_begin(uint8_t combat) __banked {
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
    gotoxy(0, 16); printf("Saved on cartridge");
    gotoxy(0, 17); printf("B: BACK");
}

/* One description per existing flag. No extra preference or save bytes. */
static const char *const option_labels[ST_PREF_COUNT]={
    "Auto fuel","Auto repair","Ignore police","Ignore pirates","Ignore traders",
    "Skip orbit trade","Reserve fees","Buy news","Price difference","Loan reminder",
    "Auto combat"
};
static const char *const option_help[ST_PREF_COUNT]={
    "Refuel if affordable","Repair if affordable","Pass safe patrols","Pass safe pirates",
    "Pass safe traders","Pass trade offers","Keep voyage fees","Buy when opened",
    "Compare avg. prices","Remind every 5 days","Repeat chosen action"
};
static void option_footer(const STGame *g,uint8_t selected){
    fill_bkg_rect(0,16,20u,2u,0u);
    if(selected==ST_PREF_COUNT-1u){
        uint16_t speed=g->preferences&ST_PREF_SPEED_MASK;
        gotoxy(0,16);printf("Speed: %s",speed==ST_PREF_SPEED_FAST?"Fast":speed==ST_PREF_SPEED_SLOW?"Slow":"Medium");
        gotoxy(0,17);printf("A TOG L/R SEL OPT");return;
    }
    gotoxy(0,16);
    printf("%s",selected==ST_PREF_COUNT?"L/R CHANGE  A RESET":option_help[selected]);
    gotoxy(0,17);
    printf("%s",selected==ST_PREF_COUNT?"B BACK":"A TOGGLE  B BACK");
}
void st_update_flight_option(const STGame *g,uint8_t selected) __banked {
    fill_bkg_rect(17,4u+selected,3u,1u,0u);
    if(selected==ST_PREF_COUNT){
        gotoxy(18,4u+selected);printf("%u",(unsigned)g->leave_empty);
    }else{
        gotoxy(17,4u+selected);printf("%s",(g->preferences&(1u<<selected))?"ON":"OFF");
    }
    if(selected==ST_PREF_COUNT-1u)option_footer(g,selected);
}
void st_move_flight_option(const STGame *g,uint8_t previous,uint8_t selected) __banked {
    gotoxy(0,4u+previous);putchar(' ');
    gotoxy(0,4u+selected);putchar('>');
    option_footer(g,selected);
}
void st_draw_flight_options(const STGame *game,uint8_t selected) __banked {
    uint8_t i;
    gotoxy(0,3);printf("FLIGHT OPTIONS");
    for(i=0u;i<=ST_PREF_COUNT;i++){
        gotoxy(0,(uint8_t)(4u+i));
        printf("%c%s",selected==i?'>':' ',i==ST_PREF_COUNT?"Leave bays empty":option_labels[i]);
        st_update_flight_option(game,i);
    }
    option_footer(game,selected);
}
