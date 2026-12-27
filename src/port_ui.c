/* Starport Trader port report and control reference.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 22 /* Dedicated port report/settings; keep preview font out of bank 9. */

#include "ui_controls.h"
#include "console_art.h"
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "audio.h"
#include "cinematic.h"
#include "port_ui.h"
#include "port_report_tiles.h"
#include "ui_colors.h"
#include "approach.h"
#include "switch_tiles.h"
#ifdef ST_UI_FONT_PREVIEW
#include "ui_font.h"
#endif
#include "encounter_ui.h"
#include "sram_gb.h"
#include "campaign.h"
#include "cargo_quests.h"
#include "experiment.h"
#include "bank_rules.h"
#include "scenario_rules.h"
#include "public_activity.h"

/* Render in this ROM bank; never return a bank-local string pointer to
 * a caller in the Navigator bank. Longest label plus prefix is 20 cells. */
void st_draw_resource_line(uint8_t row,uint8_t resource) __banked {
    static const char *const resources[]={"Nothing special","Mineral rich","Mineral poor","Desert","Sweetwater oceans","Rich soil","Poor soil","Rich fauna","Lifeless","Weird mushrooms","Special herbs","Artistic populace","Warlike populace"};
    gotoxy(0,row);
    printf("R: %s",resource<sizeof(resources)/sizeof(resources[0])?resources[resource]:"Unknown");
}

/* Same bounded decimal rendering as the banking UI; no printf long
 * dependency, heap allocation or persistent scratch. */
static void port_debt_amount(uint32_t value){
    char digits[8];
    uint8_t i=0u;
    do{digits[i++]=(char)('0'+value%10UL);value/=10UL;}while(value && i<sizeof(digits));
    while(i)putchar(digits[--i]);
}
/* Owner-selected split dashboard. BG0 only, no resident BG1 writes.
 * The shared font/emphasis and keycap patterns remain untouched. */
static const palette_color_t port_crest_ink[4]={
    RGB(1,4,9),RGB(8,13,18),RGB(14,22,27),RGB(31,28,16)
};
static void port_meter(uint8_t x,uint8_t value,uint8_t role){
    if(value>7u)value=7u;
    set_bkg_tiles(x,10u,6u,1u,port_report_meter_maps[value]);
    fill_bkg_rect_attributes(x,10u,6u,1u,role);
    VBK_REG=VBK_TILES;
}
static void port_report_art(uint8_t politics,uint8_t police,uint8_t pirates){
    static const uint8_t crest_map[4]={192u,193u,194u,195u};
    uint8_t pirate_role=pirates>=5u?ST_UI_DANGER:pirates?ST_UI_CAUTION:ST_UI_GOOD;
    VBK_REG=VBK_TILES;
    if(politics<17u){
        set_bkg_data(192u,4u,port_report_crests[politics]);
        set_bkg_palette(7u,1u,port_crest_ink);
        set_bkg_tiles(0u,1u,2u,2u,crest_map);
        fill_bkg_rect_attributes(0u,1u,2u,2u,7u);
        VBK_REG=VBK_TILES;
    }
    set_bkg_data(196u,ST_PORT_METER_COUNT,port_report_meters);
    set_bkg_data(ST_PORT_POLICE_ICON,3u,port_report_icons);
    set_bkg_tile_xy(19u,3u,ST_PORT_HEADING_TRIM);
    set_bkg_tile_xy(0u,8u,ST_PORT_POLICE_ICON);
    set_bkg_tile_xy(10u,8u,ST_PORT_PIRATE_ICON);
    port_meter(0u,police,ST_UI_INFO);
    port_meter(10u,pirates,pirate_role);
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
    uint8_t good;
    uint8_t stocked = 0u,notice_color=0u,debt_color=0u;
    uint8_t reactor=game->cargo_quests.reactor;
    uint8_t urgent=(uint8_t)(reactor>=16u && reactor<=ST_REACTOR_MELTDOWN);

    uint8_t police=government->police,pirates=government->pirates;
#ifdef ST_ACHIEVEMENT_REVIEW
    police=st_scenario_police(game->galaxy.scenario,police);
    pirates=st_scenario_pirates(game->galaxy.scenario,pirates);
#endif
    for (good = 0; good < ST_GOODS; ++good) {
        if (st_game_port_buy_price(game,good) && system->stock[good]) ++stocked;
    }

    gotoxy(0, 0); printf("PORT REPORT");
    /* A persistent danger badge cannot be displaced by transient news. */
    if(urgent){gotoxy(12u,0u);printf("REACTOR!");}
    gotoxy(3u,1u);printf("%s",st_system_names[game->current]);
    gotoxy(3u,2u);printf("%s",government->name);
    gotoxy(0u,3u);printf("WORLD DATA");
    /* Ordinary labels; max-width Medium and Stock:10 fit together. */
    gotoxy(0u,4u);printf("Size:%s",sizes[market->size]);
    gotoxy(12u,4u);printf("Stock:");
    gotoxy(stocked<10u?19u:18u,4u);printf("%u",(unsigned)stocked);
    gotoxy(0u,5u);printf("Tech %u: %s",(unsigned)market->tech,tech[market->tech]);
    gotoxy(0u,6u);printf("Market: %s",conditions[market->status]);
    st_draw_resource_line(7u,market->resource);
    gotoxy(1u,8u);printf("POLICE");
    gotoxy(11u,8u);printf("PIRATES");
    /* The full ten-character activity descriptions fit each half. */
    gotoxy(0u,9u);printf("%u %s",(unsigned)police,st_public_activity[police]);
    gotoxy(10u,9u);printf("%u %s",(unsigned)pirates,st_public_activity[pirates]);
    gotoxy(0u,11u);printf("Blasters");
    gotoxy(government->blasters_ok?18u:17u,11u);printf("%s",government->blasters_ok?"OK":"Ban");
    gotoxy(0u,12u);printf("Alien Crystals");
    gotoxy(government->crystals_ok?18u:17u,12u);printf("%s",government->crystals_ok?"OK":"Ban");
    gotoxy(0u,13u);
    notice_color=ST_UI_CAUTION;
    if(game->cargo_quests.notice==ST_CARGO_NOTICE_MELTDOWN){
        printf("Reactor melted down");notice_color=ST_UI_DANGER;
    }else if(game->experiment_news & ST_EX_NEWS_RIP)printf("Warp redirected!");
    else if(game->experiment_news & ST_EX_NEWS_FAILURE){printf("Experiment failed!");notice_color=ST_UI_DANGER;}
    else if(game->experiment_news & ST_EX_NEWS_JUMP){printf("Singularity used");notice_color=ST_UI_INFO;}
    else if(urgent && (game->cargo_quests.notice==ST_CARGO_NOTICE_NONE ||
                       game->cargo_quests.notice==ST_CARGO_NOTICE_DANGER)){
        uint8_t left=reactor<19u?(uint8_t)(19u-reactor):0u;
        printf("Reactor %u safe warp%s",(unsigned)left,left==1u?"":"s");notice_color=ST_UI_DANGER;
    }else switch(game->cargo_quests.notice){
        case ST_CARGO_NOTICE_REACTOR:printf("Reactor uses fuel");break;
        case ST_CARGO_NOTICE_DANGER:printf("REACTOR DANGER!");notice_color=ST_UI_DANGER;break;
        case ST_CARGO_NOTICE_FOOD:printf("Tribbles ate food");break;
        case ST_CARGO_NOTICE_CRYSTALS:printf("Tribbles ate crystal");break;
        case ST_CARGO_NOTICE_RADIATION:printf("Tribbles irradiated");break;
        case ST_CARGO_NOTICE_OG:printf("Og: Lightning Shield");notice_color=ST_UI_GOOD;break;
        default:notice_color=0u;break;
    }
    /* Debt is independent of arrival news; show the actual balance, even
     * if the reminder preference is off or another alert is present. */
    gotoxy(0,14);
    if(game->debt>=ST_BANK_DEBT_WARNING){
        printf("DEBT! ");debt_color=ST_UI_DANGER;
    }else if((game->preferences&ST_PREF_LOAN_REMIND) && game->debt && game->days && game->days%5u==0u){
        printf("Loan due: ");debt_color=ST_UI_CAUTION;
    }
    if(debt_color){port_debt_amount(game->debt);printf(" cr");}
    gotoxy(0u,15u);printf("L: Crew  Up: Options");
    gotoxy(0,16);printf("R: Quests  SEL: News");
    st_ui_action_footer(st_campaign_event(game)?ST_CTL_SPECIAL:ST_CTL_NONE,ST_CTL_BACK,6u);

    st_ui_colors_begin(1u);
    st_ui_color_row(0u,urgent?ST_UI_DANGER:ST_UI_HEADING);
    st_ui_color_row(1u,ST_UI_INFO);
    st_ui_color_row(3u,ST_UI_HEADING);
    /* Normal font labels; only these five/six cells get the data accent. */
    fill_bkg_rect_attributes(0u,4u,5u,1u,ST_UI_INFO);
    fill_bkg_rect_attributes(12u,4u,6u,1u,ST_UI_INFO);
    VBK_REG=VBK_TILES;
    st_ui_color_row(5u,ST_UI_INFO);
    if(market->status)st_ui_color_row(6u,ST_UI_CAUTION);
    /* A one-cell gap separates the headings without truncating either
     * of the full-width activity values below them. */
    fill_bkg_rect_attributes(0u,8u,9u,1u,ST_UI_HEADING);
    fill_bkg_rect_attributes(10u,8u,10u,1u,ST_UI_HEADING);
    fill_bkg_rect_attributes(0u,9u,10u,1u,ST_UI_INFO);
    fill_bkg_rect_attributes(10u,9u,10u,1u,
        pirates>=5u?ST_UI_DANGER:pirates?ST_UI_CAUTION:ST_UI_GOOD);
    fill_bkg_rect_attributes(17u,11u,3u,1u,government->blasters_ok?ST_UI_GOOD:ST_UI_DANGER);
    fill_bkg_rect_attributes(17u,12u,3u,1u,government->crystals_ok?ST_UI_GOOD:ST_UI_DANGER);
    VBK_REG=VBK_TILES;
    if(notice_color)st_ui_color_row(13u,notice_color);
    if(debt_color)st_ui_color_row(14u,debt_color);
    st_ui_color_row(15u,ST_UI_INFO);
    st_ui_color_row(16u,ST_UI_INFO);
#ifdef ST_UI_FONT_PREVIEW
    st_ui_emphasis_load();
    st_ui_emphasize_text(0u,0u,"PORT REPORT");
    st_ui_emphasize_text(3u,1u,st_system_names[game->current]);
    st_ui_emphasize_text(0u,3u,"WORLD DATA");
    st_ui_emphasize_text(1u,8u,"POLICE");
    st_ui_emphasize_text(11u,8u,"PIRATES");
#endif
    port_report_art(market->politics,police,pirates);
    st_terminal_details(stocked,urgent,notice_color|debt_color|urgent);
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
/* Screen-local state cells: teal means enabled, muted slate means
 * disabled, not a recommendation. Text stays explicit in either case.
 * The selected label band is independent from the current value. */
static const palette_color_t option_text[4]={
    RGB(1,4,9),RGB(7,13,19),RGB(20,23,25),RGB(31,29,22)
};
static const palette_color_t option_states[2][4]={
    {RGB(1,4,9),RGB(1,9,12),RGB(17,31,18),RGB(25,31,29)},
    {RGB(1,4,9),RGB(4,8,13),RGB(16,21,24),RGB(24,26,27)}
};
static void option_focus(uint8_t selected,uint8_t active){
    fill_bkg_rect_attributes(0u,4u+selected,17u,1u,active?ST_UI_HEADING:0u);
    VBK_REG=VBK_TILES;
}
static void option_footer(const STGame *g,uint8_t selected){
    uint8_t action=ST_CTL_TOGGLE;
    fill_bkg_rect(0,16,20u,2u,0u);
    gotoxy(0,16);
    if(selected==ST_PREF_COUNT-1u){
        uint16_t speed=g->preferences&ST_PREF_SPEED_MASK;
        /* Keep direction/speed and Select in one 19-cell secondary row,
         * leaving the ordinary A/B controls on their shared footer. */
        printf("L/R:%s",speed==ST_PREF_SPEED_FAST?"Fast":speed==ST_PREF_SPEED_SLOW?"Slow":"Medium");
        gotoxy(11,16);printf("SEL:Opts");
    }else if(selected==ST_PREF_COUNT){
        printf("L/R: Change reserve");
        action=g->leave_empty?ST_CTL_RESET:ST_CTL_NONE;
    }else{
        printf("%s",option_help[selected]);
    }
    st_ui_action_footer(action,ST_CTL_BACK,3u);
}
void st_update_flight_option(const STGame *g,uint8_t selected) __banked {
    fill_bkg_rect(17,4u+selected,3u,1u,0u);
    if(selected==ST_PREF_COUNT){
        gotoxy(18,4u+selected);printf("%u",(unsigned)g->leave_empty);
        fill_bkg_rect_attributes(17u,4u+selected,3u,1u,ST_UI_INFO);
    }else{
        uint8_t enabled=(g->preferences&(1u<<selected))!=0u;
        set_bkg_tiles(17u,4u+selected,3u,1u,switches_map+(enabled?3u:0u));
        fill_bkg_rect_attributes(17u,4u+selected,3u,1u,enabled?14u:15u);
    }
    VBK_REG=VBK_TILES;
    if(selected>=ST_PREF_COUNT-1u)option_footer(g,selected);
}
void st_move_flight_option(const STGame *g,uint8_t previous,uint8_t selected) __banked {
    gotoxy(0,4u+previous);putchar(' ');
    gotoxy(0,4u+selected);putchar('>');
    option_focus(previous,0u);
    option_focus(selected,1u);
    option_footer(g,selected);
}
void st_draw_flight_options(const STGame *game,uint8_t selected) __banked {
    uint8_t i;
    set_bkg_palette(0u,1u,option_text);
    st_ui_colors_begin(1u);
    set_bkg_palette(6u,2u,option_states[0]);
    fill_bkg_rect(0u,0u,20u,1u,0u);
    st_console_heading(0u,ST_HEAD_SETTINGS);
    st_panel(ST_SWITCHES,1u);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(32u,sizeof(switches_tiles)/16u,switches_tiles);
    VBK_REG=VBK_TILES;
#ifdef ST_ACHIEVEMENT_REVIEW
    fill_bkg_rect_attributes(0u,1u,20u,1u,0u);
    VBK_REG=VBK_TILES;
    fill_bkg_rect(0u,1u,20u,1u,0u);
    gotoxy(2,1);printf("START: Quick Play");
#endif
    gotoxy(2,2);printf("Select: Combat");
    gotoxy(0,3);printf("FLIGHT OPTIONS");
    st_ui_color_row(0u,ST_UI_HEADING);
    st_ui_color_row(3u,ST_UI_HEADING);
    st_ui_color_row(16u,ST_UI_INFO);
    /* Initialize the shared footer before any partial option redraw. */
    st_ui_action_footer(ST_CTL_NONE,ST_CTL_BACK,3u);
    for(i=0u;i<=ST_PREF_COUNT;i++){
        gotoxy(0,(uint8_t)(4u+i));
        printf("%c%s",selected==i?'>':' ',i==ST_PREF_COUNT?"Leave bays empty":option_labels[i]);
        st_update_flight_option(game,i);
    }
    option_focus(selected,1u);
    option_footer(game,selected);
}
