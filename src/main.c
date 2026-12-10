#ifdef __SDCC
#pragma bank 5
#endif
/* Starport Trader: Game Boy Color menus and controller input.
 * Space Trader 1.2.2 Copyright (C) 2000-2005 Pieter Spronck.
 * GPL-2.0-or-later.
 */
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "recovery.h"
#include "career.h"
#include "career_ui.h"
#include "crew.h"
#include "main_game.h"
#include "audio.h"
#include "cinematic.h"
#include "hangar.h"
#include "hub_landscape.h"
#include "dock_hull.h"
#include "shipyard_ui.h"
#include "ship_showcase.h"
#include "sram_gb.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "achievement_live.h"
#define st_sram_load(g) st_ach_live_load(g)
#endif
#include "galaxy_render.h"
#include "local_chart.h"
#include "local_chart_cache.h"
#include "local_chart_prepare.h"
#include "trade_render.h"
#include "trade_dialog_ui.h"
#include "trade_screen.h"
#include "map_projection.h"
#include "port_ui.h"
#include "flight_practice.h"
#include "campaign_ui.h"
#include "cargo_quests.h"
#include "experiment.h"
#include "encounter_ui.h"
#include "news_ui.h"
#include "mercenary_ui.h"
#include "ui_input.h"
#include "bank_ui.h"
#include "ui_colors.h"
#include "service_ui.h"
#include "equipment_ui.h"
#include "ui_font.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "achievement_controller.h"
#define st_game_purchase_ship_selected st_ach_live_ship
#define st_game_buy_equipment st_ach_live_equip
#define st_game_dump st_ach_live_dump
#define st_recovery_buy_pod st_ach_live_pod
#define st_news_buy st_ach_live_news
#define st_game_repay st_ach_live_repay
#define st_campaign_accept st_ach_live_quest
#define st_game_encounter_action st_ach_live_encounter
#define st_game_encounter_trade_amount st_ach_live_orbit_trade
#define st_game_encounter_jettison st_ach_live_jettison
#define st_game_encounter_plunder st_ach_live_plunder
#endif
#ifdef ST_MOON_FINALE_PREVIEW
#include "moon_finale.h"
#define PAGE_MOON_FINALE 47u
#endif

enum { PAGE_TITLE, PAGE_HUB, PAGE_MARKET, PAGE_TRADE, PAGE_MAP, PAGE_WARP, PAGE_SHIP, PAGE_SHIP_LIST, PAGE_SHIP_CONFIRM, PAGE_GEAR_LIST, PAGE_GEAR_CONFIRM, PAGE_GEAR_SELL, PAGE_GEAR_SELL_CONFIRM, PAGE_SETUP, PAGE_ENCOUNTER, PAGE_ENDING, PAGE_BANK, PAGE_CAREER, PAGE_RETIRE, PAGE_RANKINGS, PAGE_RESTART, PAGE_COVERAGE };
enum { PAGE_PORT_REPORT = 30, PAGE_FLIGHT_HELP, PAGE_CREW, PAGE_SPECIAL, PAGE_QUEST_LOG, PAGE_NEWS, PAGE_ROSTER, PAGE_AVERAGE, PAGE_FLIGHT_OPTIONS, PAGE_NAME, PAGE_STATS, PAGE_SLOT_SELECT, PAGE_EQUIPMENT_OVERVIEW, PAGE_BANK_AMOUNT, PAGE_SERVICE, PAGE_SERVICE_TIP, PAGE_TRACK };
static STGame game;
static STHighScores scores;
static uint8_t page=PAGE_TITLE,menu_item=0,good=0,target=0,tab_sell=0,quantity=1;
#ifdef ST_TITLE_ART_PREVIEW
static uint8_t title_menu; /* secondary menu only; never saved */
#endif
static STUIInput ui_input;
static uint8_t port_start_held; /* transient, never saved */
static uint8_t jump_mode,average_difference,map_local,track_cursor,tracked_world=ST_SYSTEMS;
static uint8_t dumping; /* 0 market, 1 dump, 2 jettison, 3 plunder, 4 orbit buy, 5 orbit sell */
static uint32_t ticks=1UL;
static uint8_t setup_difficulty=2u,setup_selection=0u;
static uint8_t setup_skills[4]={5u,5u,5u,5u};
static char setup_name[ST_SCORE_MAX_NAME+1u];
static uint8_t setup_points_remaining(void){
    uint8_t i,sum=0;
    for(i=0;i<4;i++)sum=(uint8_t)(sum+setup_skills[i]);
    return (uint8_t)(20u-sum);
}
static uint8_t saved_game_status=ST_SAVE_EMPTY;
/* Dirty-only port autosave: approximately five seconds of idle VBlanks. */
#define ST_PORT_SAVE_IDLE_FRAMES 300u
static uint16_t pending_save;
static uint8_t resume_failed;
static uint8_t slot_cursor;
static uint8_t restart_origin;
static uint8_t arrival_frames;
/* Explicit VRAM ownership, not a saved/cache identity. The same landed
 * visit may retain hub bank-1 scenery/hull and bank-0 medium glyphs
 * across an audited allowlist of text-only/bank-0 pages. All other pages
 * and actual travel invalidate it. Title resume retains glyphs only. */
static uint8_t terminal_report_roundtrip;
static uint16_t drawn_encounter_round;
static uint8_t enc_feedback=ST_ENC_OUTCOME_ADVANCED;
static uint8_t enc_choice=0u,enc_good=0u,enc_confirm=0u;
/* Only active in the current contact, never serialized. */
static uint8_t enc_auto,enc_last_action,enc_one,help_return;
static uint8_t bank_feedback=0u,warp_error=ST_TRADE_OK;
static STBankAmount bank_edit;
static uint8_t coverage_feedback=ST_TRADE_NONE;
static uint8_t ship_menu=0,chosen_ship=2,gear_category=0,gear_item=0,gear_slot=0,ship_feedback=255;
static uint8_t ship_keep,gear_return,ship_details;
static uint8_t service_choice,service_return,service_done,tip_return,tip_yes;
static uint8_t sell_category;
static uint8_t crew_role;
static uint8_t campaign_feedback=255u,quest_return,quest_page,quest_pages;
static uint8_t news_index,news_feedback,flight_option;
static uint8_t roster_selected,roster_confirm,roster_feedback;
static const uint8_t menu_pages[]={PAGE_MARKET,PAGE_MAP,PAGE_SHIP,PAGE_SERVICE,PAGE_BANK,PAGE_CAREER};

#define HUB_ITEMS ((uint8_t)(sizeof(menu_pages)/sizeof(menu_pages[0])))
#define SHIP_ITEMS ST_SHIPYARD_ACTION_COUNT
static uint8_t ship_item_count(void){
    return game.services.crew_roles ? SHIP_ITEMS : SHIP_ITEMS-1u;
}
static uint8_t item_count(void){
    if(gear_category==ST_EQUIP_WEAPON)return ST_BUYABLE_WEAPONS;
    if(gear_category==ST_EQUIP_SHIELD)return ST_BUYABLE_SHIELDS;
    return ST_BUYABLE_GADGETS;
}


#ifndef ST_MARKET_PACKET_FAST
#ifdef ST_MOON_FINALE_PREVIEW
/* Only the market reference path still needs the controller writer.
 * Share career UI's bounded writer in a finale-enabled reference ROM. */
#define print_credits st_draw_credit_amount
#else
/* GBDK's compact console printf does not reliably implement %lu.
 * Render full 32-bit credit totals ourselves rather than showing literal "lu".
 */
static void print_credits(uint32_t value) {
    char digits[11];
    uint8_t n=0,i;
    do {
        digits[n++]=(char)('0'+(uint8_t)(value%10UL));
        value/=10UL;
    }while(value && n<10);
    for(i=0;i<n/2u;i++){
        char swap=digits[i];
        digits[i]=digits[n-1u-i];
        digits[n-1u-i]=swap;
    }
    digits[n]='\0';
    printf("%s",digits);
}
#endif
#endif


#ifdef ST_ACHIEVEMENT_REVIEW
#define max_trade_quantity() st_ach_review_quantity(&game,good,enc_good,dumping,tab_sell)
#define trade_price() st_ach_review_price(&game,good,enc_good,dumping,tab_sell)
#else
static uint8_t max_trade_quantity(void){
    uint16_t n;
    if(!dumping)return st_trade_screen_max_quantity(&game,good,tab_sell);
    n=dumping==1u ? st_game_dump_limit(&game,good) : dumping==3u ? st_game_encounter_plunder_limit(&game,enc_good) :
        dumping>=4u ? st_game_encounter_trade_limit(&game,dumping==4u?ST_ENC_ACTION_BUY:ST_ENC_ACTION_SELL,enc_good) : game.cargo[enc_good];
    return (uint8_t)(n>75u?75u:n);
}
static uint16_t trade_price(void){
    uint8_t selected=dumping>=2u?enc_good:good;
    return dumping==1u ? 5u*(game.difficulty+1u) :
           dumping>=4u ? st_game_encounter_quote(&game,dumping==4u?ST_ENC_ACTION_BUY:ST_ENC_ACTION_SELL,selected) :
           dumping>=2u ? 0u : tab_sell?game.sell_price[selected]:game.buy_price[selected];
}
#endif
/* Keep useful location context. Each screen owns its actual heading;
 * branding belongs to the title art and credits, not ordinary play. */
static void header(void){
    if(page==PAGE_MAP && !jump_mode){gotoxy(0,0);printf("MAP START: LOCAL");}
    gotoxy(0,1);printf("%s",st_system_names[game.current]);
}
#ifdef ST_ACHIEVEMENT_REVIEW
#define route_target(from,to) st_ach_review_route(&game,jump_mode,to)
#define choose_target(direction) (target=st_ach_review_target(&game,jump_mode,target,direction))
#else
static uint8_t route_target(uint8_t from,uint8_t to){
    (void)from;
    return jump_mode ? to<ST_SYSTEMS && to!=game.current : st_map_is_reachable(&game,to);
}
static void choose_target(uint8_t direction){
    uint8_t n=0,idx=target;
#ifndef ST_MAP_NAV_REFERENCE
    if(!jump_mode){
        target=st_map_next_target(&game,target,direction);
        return;
    }
#endif
    while(n++ < ST_SYSTEMS) {
        if(direction){
#ifdef ST_MAP_NAV_REFERENCE
            idx=(uint8_t)((idx+1u)%ST_SYSTEMS);
#else
            if(++idx==ST_SYSTEMS)idx=0u;
#endif
        }
        else idx=(idx==0)?ST_SYSTEMS-1:idx-1;
        if(route_target(game.current,idx)){target=idx;return;}
    }
}
#endif
/* Palette zero is reserved for console characters. */
static const palette_color_t palette_classic[4] = {
    RGB(31,30,25), RGB(23,26,25), RGB(10,18,22), RGB(2,6,13)
};
static const palette_color_t palette_navigator[4] = {
    RGB(1,4,9), RGB(3,14,17), RGB(8,22,23), RGB(27,31,28)
};
static const palette_color_t palette_cinematic[4] = {
    RGB(2,4,10), RGB(13,9,23), RGB(23,18,28), RGB(31,27,17)
};
static void apply_palette(void) {
    if(arrival_frames || page==PAGE_TITLE || page==PAGE_WARP || page==PAGE_ENCOUNTER || page==PAGE_ENDING)
        set_bkg_palette(0,1,palette_cinematic);
    else if(page==PAGE_HUB || page==PAGE_MAP || page==PAGE_PORT_REPORT || page==PAGE_CREW || page==PAGE_SERVICE ||
            (page>=PAGE_SHIP && page<=PAGE_GEAR_SELL_CONFIRM) || page==PAGE_EQUIPMENT_OVERVIEW)
        set_bkg_palette(0,1,palette_navigator);
    else set_bkg_palette(0,1,palette_classic);
}

#if defined(ST_LOCAL_CACHE_ENABLED) && defined(ST_LOCAL_PRECACHE_PREVIEW)
/* The chart belongs to the landed planet, not the currently open menu.
 * Recheck its exact context only after operations that can change it. */
#define ST_PRECACHE_VALIDATE() st_local_precache_validate(&game,tracked_world)
#else
#define ST_PRECACHE_VALIDATE() ((void)0)
#endif
static void draw(void){
#ifdef ST_LOCAL_CACHE_ENABLED
#ifdef ST_LOCAL_PRECACHE_PREVIEW
    /* All landed views share the plan. Title/ending/encounter are
     * lifecycle boundaries; successful travel resets before arrival. */
    if(page==PAGE_TITLE || page==PAGE_ENDING || page==PAGE_ENCOUNTER ||
       (page==PAGE_TRADE && dumping>=2u))st_local_cache_reset();
#else
    if(arrival_frames || (page!=PAGE_MAP && page!=PAGE_HUB &&
       page!=PAGE_WARP && page!=PAGE_AVERAGE))st_local_cache_reset();
#endif
#endif
    /* Route music by location and narrative state, not every redraw. */
    if(arrival_frames || page==PAGE_FLIGHT_HELP)
        st_audio_set_scene(ST_MUSIC_NONE);
    else if(page==PAGE_ENDING || (page==PAGE_RESTART && restart_origin==PAGE_ENDING)
#ifdef ST_MOON_FINALE_PREVIEW
         || page==PAGE_MOON_FINALE
#endif
    )st_audio_set_scene(game.game_over==ST_CAREER_CHARTERED ? ST_MUSIC_VICTORY :
                        game.game_over==ST_CAREER_RETIRED ? ST_MUSIC_RETIREMENT : ST_MUSIC_DEFEAT);
    else if(page==PAGE_TITLE || page==PAGE_SETUP || page==PAGE_NAME ||
            page==PAGE_RANKINGS || page==PAGE_SLOT_SELECT ||
            (page==PAGE_RESTART && (restart_origin==PAGE_TITLE || restart_origin==PAGE_SETUP)))
        st_audio_set_scene(ST_MUSIC_TITLE);
    else if(page==PAGE_ENCOUNTER || (page==PAGE_TRADE && dumping>=2u))
        st_audio_set_scene(ST_MUSIC_ENCOUNTER);
    else if(page==PAGE_MAP || page==PAGE_WARP || page==PAGE_AVERAGE)
        st_audio_set_scene(ST_MUSIC_NAVIGATION);
    else if(page==PAGE_SPECIAL)st_audio_set_scene(ST_MUSIC_QUEST);
    else st_audio_set_scene(ST_MUSIC_DOCK);
    st_dock_fire_clear();
    st_cinematic_clear();
    st_trade_render_clear();
    st_clear_ship_portrait();
    /* The full T7 renderer overwrites all visible map/attribute cells,
     * including blank HUD/footer cells. Do not erase them twice before
     * uploading the scene. Other pages keep their existing clear paths.
     */
    if(!arrival_frames && page==PAGE_HUB && ST_HUB_FULL_SCENE(game.galaxy.systems[game.current].market.tech)){
        uint8_t retained=terminal_report_roundtrip;
        terminal_report_roundtrip=0u;
        st_draw_hub(&game,menu_item,enc_feedback,retained);
#ifndef ST_HUB_RESIDENT_REFERENCE
        /* A completed full-scene draw establishes ownership again. */
        terminal_report_roundtrip=ST_HUB_RETAIN_SCENE|ST_HUB_RETAIN_EMPHASIS;
#endif
        return;
    }
#ifdef ST_HUB_RESIDENT_REFERENCE
    if(arrival_frames || page!=PAGE_PORT_REPORT)terminal_report_roundtrip=0u;
#else
    /* Market/icons, galactic map/gauges and report preserve BG1 scenery
     * and the BG0 emphasis range. Packed local maps still own BG1.
     * Invalidate before the direct local renderer below, not after it. */
    if(arrival_frames || game.encounter.active ||
       (page!=PAGE_PORT_REPORT && page!=PAGE_MARKET &&
        (page!=PAGE_TRADE || dumping>=2u) &&
        (page!=PAGE_MAP || map_local) &&
        page!=PAGE_WARP && page!=PAGE_AVERAGE))
        terminal_report_roundtrip=0u;
#endif
#if !defined(ST_LOCAL_REDRAW_REFERENCE) && !defined(ST_UI_CLEAR_REFERENCE)
    /* The local chart owns all 20x18 visible BG tiles and attributes:
     * its two HUD rows, complete raster/rails, and three footer rows.
     * Like the full spaceport, publish directly rather than erase both
     * planes and draw a generic heading/palette that it replaces.
     * Keep all common art/sprite/audio/cache cleanup above. Only use
     * this for the ordinary fixed-screen console configuration. */
    if(!arrival_frames && page==PAGE_MAP && map_local &&
       !SCX_REG && !SCY_REG && !(LCDC_REG&0x28u) && !(VBK_REG&1u)){
        st_draw_local_chart(&game,target,tracked_world);
        return;
    }
#endif
    st_ui_colors_clear();
    /* Finance owns its palette and complete heading, including the blank
     * second row. Do not print a generic title/world and immediately
     * replace it, or install a palette that finance immediately replaces.
     * Keep the common art/attribute cleanup and full console clear. */
    if(!arrival_frames && (page==PAGE_BANK || page==PAGE_BANK_AMOUNT || page==PAGE_COVERAGE)){
        st_ui_clear_screen();
        if(page==PAGE_BANK)st_draw_bank(&game,bank_feedback);
        else if(page==PAGE_BANK_AMOUNT)st_draw_bank_amount(&game,&bank_edit);
        else st_draw_coverage(&game,coverage_feedback);
        return;
    }
#if defined(ST_MARKET_DIRECT_PREVIEW) && defined(ST_MARKET_PACKET_FAST) && !defined(ST_UI_CLEAR_REFERENCE)
    /* Market packet replaces row 0 and rows 2..13; its live footer
     * replaces rows 14 and 16. Clear only the three remaining text
     * rows before the existing header/controls publish. Palette 0 is
     * established by the market renderer itself. The common ownership,
     * attribute, audio and sprite cleanup above is unchanged. */
    if(!arrival_frames && page==PAGE_MARKET &&
       !SCX_REG && !SCY_REG && !(LCDC_REG&0x28u) && !(VBK_REG&1u)){
        fill_bkg_rect(0u,1u,20u,1u,0u);
        fill_bkg_rect(0u,15u,20u,1u,0u);
        fill_bkg_rect(0u,17u,20u,1u,0u);
    }else
#endif
    {
        apply_palette();
        if(page==PAGE_TITLE)cls();
        else st_ui_clear_screen();
    }
    if(arrival_frames){
        gotoxy(1,14);printf("ARRIVING AT");
        gotoxy(1,15);printf("%s",st_system_names[game.current]);
        gotoxy(1,17);printf("A/B: SKIP");
        st_cinematic_arrival(&game);
        return;
    }
    if(page==PAGE_TITLE){
#ifdef ST_TITLE_ART_PREVIEW
        if(!title_menu){
            st_cinematic_title_prompt(resume_failed?3u:saved_game_status==ST_SAVE_RESULT?2u:saved_game_status?1u:0u);
        }else{
            st_draw_title_menu(saved_game_status,resume_failed,st_sram_selected_slot()+1u,st_audio_enabled());
        }
#else
        gotoxy(1,12);printf("START: NEW GAME");
        if(saved_game_status){
            gotoxy(1,13);printf("%s",resume_failed?"SAVE UNREADABLE":saved_game_status==ST_SAVE_RESULT ? "A: LAST RESULT" : "A: CONTINUE");
        }else{gotoxy(1,13);printf("NEW? RIGHT: GUIDE");}
        gotoxy(1,14);printf("SELECT: COMMANDER");
        gotoxy(1,15);printf("DOWN: RANKINGS");
        gotoxy(1,16);printf("B: SOUND %s",st_audio_enabled() ? "ON" : "OFF");
        gotoxy(1,17);printf("UP:SLOTS %u R:HELP",(unsigned)(st_sram_selected_slot()+1u));
        st_cinematic_title();
#endif
#ifdef ST_UI_FONT_PREVIEW
        /* The title animation uses bank 1 only. Prepare the medium glyphs
         * while showing the title, not inside the time-critical resume. */
        if(saved_game_status)st_ui_emphasis_load();
#endif
        return;
    }
    if(page==PAGE_FLIGHT_HELP){st_draw_flight_help(&game);return;}
    if(page==PAGE_SETUP){st_draw_setup(setup_skills,setup_difficulty,setup_selection,setup_points_remaining(),setup_name);return;}
    if(page==PAGE_NAME){st_draw_name_editor();return;}
    if(page==PAGE_SLOT_SELECT){st_draw_save_slots(slot_cursor);return;}
    if(page==PAGE_RANKINGS){st_sram_load_all_scores(&scores);st_draw_rankings(&scores);return;}
    if(page==PAGE_RESTART){
        gotoxy(0,2);printf("START A NEW CAREER");
        gotoxy(0,6);printf("Replace the saved");
        gotoxy(0,7);printf("career in slot %u?",(unsigned)(st_sram_selected_slot()+1u));
        gotoxy(0,10);printf("Rankings are kept.");
        gotoxy(0,15);printf("A: START NEW CAREER");
        gotoxy(0,17);printf("B: CANCEL");
        return;
    }
    if(page==PAGE_SHIP_LIST && !ship_details){st_draw_ship_showcase(&game,chosen_ship);return;}
    header();
    if(page==PAGE_SERVICE_TIP){st_draw_service_tip(&game,tip_yes);return;}
    if(page==PAGE_SERVICE){st_draw_service(&game,service_choice,service_done);return;}
    if(page==PAGE_PORT_REPORT){st_draw_port_report(&game);return;}
    if(page==PAGE_FLIGHT_OPTIONS){st_draw_flight_options(&game,flight_option);return;}
    if(page==PAGE_SPECIAL){st_draw_campaign_event(&game,campaign_feedback);return;}
    if(page==PAGE_QUEST_LOG){quest_pages=st_draw_campaign_log(&game,quest_page);return;}
    if(page==PAGE_TRACK){st_draw_tracking(&game,track_cursor,tracked_world);return;}
    if(page==PAGE_NEWS){st_draw_news(&game,news_index,news_feedback);return;}
    if(page==PAGE_ROSTER){st_draw_mercenary_roster(&game,roster_selected,roster_confirm,roster_feedback);return;}
    if(page==PAGE_ENCOUNTER){
        st_draw_encounter(&game,enc_feedback,&enc_choice,&enc_good,&drawn_encounter_round,enc_confirm,enc_last_action,enc_auto);
        if(enc_auto){st_draw_auto_controls(&game,enc_auto);st_auto_begin(&game);}
        return;
    }
#ifdef ST_MOON_FINALE_PREVIEW
    if(page==PAGE_MOON_FINALE){st_moon_finale_begin();return;}
#endif
    if(page==PAGE_ENDING){st_draw_career_ending(&game);return;}
    if(page==PAGE_CAREER || page==PAGE_RETIRE){st_draw_career(&game,page==PAGE_RETIRE);return;}
    if(page==PAGE_STATS){st_draw_commander_stats(&game);return;}
    if(page==PAGE_HUB){
        st_draw_hub(&game,menu_item,enc_feedback,0u);
    }else if(page==PAGE_MARKET){
#ifndef ST_MARKET_PACKET_FAST
        gotoxy(0,2);printf("%s  Cr:",tab_sell?"SELL":"BUY");print_credits(game.credits);
#endif
        st_draw_market_prices(&game,good,tab_sell);
        gotoxy(0,15);printf("%s",tab_sell ? "L/R Tabs SEL: Dump" : "LEFT/RIGHT Buy/Sell");
        gotoxy(0,17);printf("B: Back");
#ifdef ST_UI_FONT_PREVIEW
#ifndef ST_HUB_RESIDENT_REFERENCE
        if(!(terminal_report_roundtrip&ST_HUB_RETAIN_EMPHASIS))
#endif
            st_ui_emphasis_load();
        st_ui_emphasize_text(0u,0u,"MARKET"); /* not hold figures */
        st_ui_emphasize_text(0u,1u,st_system_names[game.current]);
#endif
    }else if(page==PAGE_TRADE){
        st_draw_trade_dialog(&game,dumping>=2u?enc_good:good,dumping,tab_sell,quantity,max_trade_quantity(),trade_price());
    }else if(page==PAGE_MAP){
        if(map_local)st_draw_local_chart(&game,target,tracked_world);
        else st_draw_galaxy_map_mode(&game,target,jump_mode,tracked_world);
    }else if(page==PAGE_WARP){
        st_draw_warp_confirm(&game,target,jump_mode,warp_error);
    }else if(page==PAGE_AVERAGE){
        st_draw_average_prices(&game,target,average_difference);
    }else if(page==PAGE_SHIP){
        uint8_t item_total=ship_item_count();
        if(ship_menu>=item_total)ship_menu=0u;
        st_draw_shipyard_menu(&game,ship_menu,ship_feedback,item_total);
    }else if(page==PAGE_EQUIPMENT_OVERVIEW){
        st_draw_installed_gear(&game);
    }else if(page==PAGE_CREW){
        st_draw_crew_contracts(&game,crew_role,ship_feedback);
    }else if(page==PAGE_SHIP_LIST || page==PAGE_SHIP_CONFIRM){
        st_draw_ship_offer(&game,chosen_ship,page==PAGE_SHIP_CONFIRM,ship_keep);
    }else if(page==PAGE_GEAR_LIST || page==PAGE_GEAR_CONFIRM){
        st_draw_equipment_buy(&game,gear_category,gear_item,page==PAGE_GEAR_CONFIRM,ship_feedback,0u);
    }else if(page==PAGE_GEAR_SELL || page==PAGE_GEAR_SELL_CONFIRM){
        st_draw_equipment_sell(&game,sell_category,gear_slot,page==PAGE_GEAR_SELL_CONFIRM,ship_feedback,0u);
    }
}
/* Native speed switch, following the documented KEY1/STOP protocol.
 * Preserve KEY1 bit 7 when arming: real hardware ignores writes to the
 * read-only bit; PyBoy 2.9.0 erroneously stores it before toggling it.
 * As in GBDK cpu_fast/slow, mask interrupts and deselect joypad lines.
 * Only call from foreground loading paths, never an interrupt.
 */
static void loading_speed(uint8_t fast){
#ifndef ST_FORCE_NORMAL_SPEED
    uint8_t mask;
#ifdef ST_ALWAYS_DOUBLE_SPEED
    /* Opt-in experiment: all foreground calls retain native CGB turbo. */
    fast=1u;
#endif
    if(_cpu!=CGB_TYPE || ((KEY1_REG&0x80u)!=0u)==(fast!=0u))return;
    wait_vbl_done();
    mask=IE_REG;
    IE_REG=0u;
    IF_REG=0u;
    P1_REG=0x30u;
    KEY1_REG=(KEY1_REG&0x80u)|1u;
    __asm__("stop");
    IE_REG=mask;
#else
    (void)fast;
#endif
}
/* Every explicit checkpoint also flushes the pending port changes.
 * Do not alter the CRC writer, record sequence or family-bank selection. */
static void save_active(void){
#ifdef ST_ACHIEVEMENT_REVIEW
    if(!st_ach_live_save(&game,0))return;
#else
    st_sram_save(&game);
#endif
    saved_game_status=ST_SAVE_ACTIVE;
    pending_save=0u;
}
static void save_result(void){
#ifdef ST_ACHIEVEMENT_REVIEW
    if(!st_ach_live_save(&game,&scores))return;
#else
    st_sram_save_profile(&game,&scores);
#endif
    saved_game_status=ST_SAVE_RESULT;
    pending_save=0u;
}
static void mark_dirty(void){
    pending_save=ST_PORT_SAVE_IDLE_FRAMES;
}
static void idle_autosave(uint8_t keys){
    if(!pending_save)return;
    /* Do not save while a key is held or the voyage is unresolved.
     * Read-only port screens are safe: proposed menu values aren't game state. */
    if(keys || arrival_frames || game.encounter.active || game.encounter.arrival_pending ||
       game.game_over || page==PAGE_TITLE || page==PAGE_SLOT_SELECT){
        pending_save=ST_PORT_SAVE_IDLE_FRAMES;
        return;
    }
    if(--pending_save==0u)save_active();
}
static void maybe_service_tip(void){
    if(st_service_tip_pending(&game)){
        tip_return=page;tip_yes=1u;page=PAGE_SERVICE_TIP;
    }
}
static void start_new(void){
    uint16_t preferences=ST_PREF_DEFAULT;
    uint8_t leave_empty=0u,combat_options=0u,service_tips=0u;
    pending_save=0u;
#ifndef ST_HUB_RESIDENT_REFERENCE
    terminal_report_roundtrip=0u;
#endif
#ifdef ST_MAP_VISIT_CACHE
    st_map_visit_reset();
#endif
#ifdef ST_TITLE_ART_PREVIEW
    title_menu=0u;
#endif
    st_cinematic_clear();
    cls();
    gotoxy(0,5);printf("Creating galaxy...");
    loading_speed(1u);
    if(saved_game_status){
        uint8_t restored=st_sram_load(&game);
        if(restored){
            preferences=game.preferences;leave_empty=game.leave_empty;combat_options=game.combat_options;
            service_tips=game.career_extension[ST_SERVICE_TIP_BYTE];
            if(restored==ST_RESTORE_RECOVERED)st_sram_load_scores(&scores);
        }
    }
    st_name_picker_prepare(setup_name,ticks,saved_game_status);
    if(st_game_new_commander(&game,ticks ^ 0xBEEF1234UL,setup_difficulty,
          setup_skills[0],setup_skills[1],setup_skills[2],setup_skills[3])){
        game.preferences=preferences;game.leave_empty=leave_empty;game.combat_options=combat_options;
        game.career_extension[ST_SERVICE_TIP_BYTE]=service_tips;resume_failed=0u;
        (void)st_career_copy_name(game.commander_name,setup_name);
        setup_name[0]=0;
        good=0;menu_item=0;tab_sell=0;ship_menu=0;ship_feedback=255;
        gear_category=gear_item=sell_category=gear_slot=0u;
        enc_auto=0u;
        enc_confirm=0u;enc_choice=0u;enc_good=0u;enc_feedback=ST_ENC_OUTCOME_ADVANCED;
        jump_mode=map_local=0u;tracked_world=ST_SYSTEMS;target=game.current;
        page=PAGE_HUB;
#ifdef ST_ACHIEVEMENT_REVIEW
        st_ach_live_start(&game);
#endif
        save_active();maybe_service_tip();
    }else{
        page=PAGE_TITLE;
    }
    /* New-career initialization includes its first durable save. Always
     * restore normal speed before returning to interactive gameplay. */
    loading_speed(0u);
    draw();
}
static void request_new(void){
    if(!saved_game_status){start_new();return;}
    restart_origin=page;
    page=PAGE_RESTART;
    draw();
}
static void move_cursor(uint8_t old_row,uint8_t new_row){
    if(old_row==new_row)return;
    gotoxy(0,old_row);putchar(' ');
    gotoxy(0,new_row);putchar('>');
}
/* Ordinary encounter progress stays in the live WRAM game. Checkpoint
 * the voyage when it finishes (including arrest/rescue), or at a durable
 * career ending. Automatic turns are privately prepared in WRAM and
 * accepted only at their reveal boundary. */
static void accept_encounter_action(uint8_t act){
    if(enc_feedback!=ST_ENC_OUTCOME_INVALID){
        enc_choice=enc_feedback==ST_ENC_OUTCOME_STILL_FIGHTING?st_game_encounter_round_focus(&game,act):0u;
        enc_last_action=act;
    }
    if(enc_feedback!=ST_ENC_OUTCOME_INVALID){
        if(act==ST_ENC_ACTION_ATTACK || act==ST_ENC_ACTION_FLEE)st_audio_play(ST_AUDIO_COMBAT);
        if(game.game_over){
            (void)st_career_finish(&game,&scores,ST_CAREER_DEFEAT);
            save_result();
            page=PAGE_ENDING;
        }else{
            if(!game.encounter.active)save_active();
            page=game.encounter.active ? PAGE_ENCOUNTER : PAGE_HUB;
        }
    }else st_audio_play(ST_AUDIO_CANCEL);
    enc_auto=0u;
    if(enc_feedback==ST_ENC_OUTCOME_STILL_FIGHTING && page==PAGE_ENCOUNTER &&
       st_auto_after_round(&game,act,enc_one)){
        enc_auto=act;
    }
}
static void resolve_encounter_action(uint8_t act){
    st_auto_note_before(&game);
    enc_feedback=st_game_encounter_action(&game,act);
    accept_encounter_action(act);
}
/* Both port map shortcuts preserve the current hub selection and
 * revalidate the remembered normal destination against current fuel. */
static void enter_port_map(uint8_t local){
    page=PAGE_MAP;jump_mode=0u;map_local=local;st_map_view_reset();
    if(!route_target(game.current,target)){target=game.current;choose_target(1);}
}
static void press(uint8_t key){
    uint8_t limit;
#ifdef ST_ACHIEVEMENT_REVIEW
    if((page==PAGE_RANKINGS && key==J_SELECT) || (page==PAGE_CAREER && key==J_LEFT)){
        st_ach_live_browse(page==PAGE_CAREER?&game:0);
        ui_input.last_keys=joypad();st_ui_disarm(&ui_input);draw();return;
    }
#endif
#ifdef ST_TITLE_ART_PREVIEW
    if(page==PAGE_TITLE){
        if(!title_menu){
            if(key&(J_A|J_START)){
                if(resume_failed){title_menu=1u;draw();return;}
                key=saved_game_status?J_A:J_START;
            }else if(key&J_SELECT){title_menu=1u;draw();return;}
            else return;
        }else if(key&J_LEFT){title_menu=0u;draw();return;}
    }
#endif
    if(page==PAGE_TITLE && (key & J_B)){
        st_audio_toggle();
        st_save_cartridge_options();
        draw();return;
    }
    if(key & J_B)st_audio_play(ST_AUDIO_CANCEL);
    else if(key & (J_A|J_START|J_SELECT))st_audio_play(ST_AUDIO_CONFIRM);
    else if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT))st_audio_play(ST_AUDIO_MOVE);
    /* Pure cursor moves cannot change game state. Do not clear/redraw
     * static screens or checksum every bank just to move an arrow. */
    if(key==J_UP || key==J_DOWN){
        uint8_t old;
        if(page==PAGE_HUB && enc_feedback==ST_ENC_OUTCOME_ADVANCED){
            old=menu_item;
            menu_item=key==J_UP?(menu_item?menu_item-1u:HUB_ITEMS-1u):(uint8_t)((menu_item+1u)%HUB_ITEMS);
            st_move_hub_cursor(old,menu_item);
            return;
        }
        if(page==PAGE_MARKET){
            old=good;
            good=key==J_UP?(good?good-1u:ST_GOODS-1u):(uint8_t)((good+1u)%ST_GOODS);
            st_move_market_cursor(&game,old,good,tab_sell);
            return;
        }
        if(page==PAGE_SHIP_LIST && !ship_details){
            chosen_ship=key==J_UP?(chosen_ship?chosen_ship-1u:ST_BUYABLE_SHIPS-1u):
                (uint8_t)((chosen_ship+1u)%ST_BUYABLE_SHIPS);
            st_draw_ship_showcase(&game,chosen_ship);return;
        }
        if(page==PAGE_SHIP){
            old=ship_menu;
            ship_menu=key==J_UP?(ship_menu?ship_menu-1u:ship_item_count()-1u):
                (uint8_t)((ship_menu+1u)%ship_item_count());
            move_cursor((uint8_t)(8u+old),(uint8_t)(8u+ship_menu));
            st_draw_ship_service_hint(&game,ship_menu);
            if(ship_feedback!=255u){
                ship_feedback=255u;fill_bkg_rect(0,15,20,1,0u);
            }
            return;
        }
        if(page==PAGE_FLIGHT_OPTIONS){
            old=flight_option;
            flight_option=key==J_UP?(flight_option?flight_option-1u:ST_PREF_COUNT):
                (uint8_t)((flight_option+1u)%(ST_PREF_COUNT+1u));
            st_move_flight_option(&game,old,flight_option);
            return;
        }
        if(page==PAGE_SLOT_SELECT){
            old=slot_cursor;
            slot_cursor=key==J_UP?(slot_cursor?slot_cursor-1u:ST_SAVE_CAREERS-1u):(uint8_t)((slot_cursor+1u)%ST_SAVE_CAREERS);
            move_cursor((uint8_t)(3u+3u*old),(uint8_t)(3u+3u*slot_cursor));
            return;
        }
    }
    if(page==PAGE_TITLE){
        if(key & J_START)request_new();
        else if(key & J_SELECT){page=PAGE_SETUP;draw();}
        else if(key & J_UP){slot_cursor=st_sram_selected_slot();page=PAGE_SLOT_SELECT;draw();}
        else if(key & J_DOWN){page=PAGE_RANKINGS;draw();}
        else if(key & J_RIGHT){help_return=PAGE_TITLE;st_flight_help_begin(0u);page=PAGE_FLIGHT_HELP;draw();}
        else if((key & J_A) && saved_game_status && !resume_failed){
            uint8_t restored;
#ifdef ST_MAP_VISIT_CACHE
            st_map_visit_reset();
#endif
            loading_speed(1u);
            restored=st_sram_load(&game);
            if(!restored){loading_speed(0u);resume_failed=1u;draw();return;}
#ifdef ST_TITLE_ART_PREVIEW
            title_menu=0u;
#endif
            if(restored==ST_RESTORE_RECOVERED){
                /* Scores were loaded before semantic recovery. Refresh
                 * before a pending defeat can commit its final result. */
                st_sram_load_scores(&scores);
                saved_game_status=game.game_over ? ST_SAVE_RESULT : ST_SAVE_ACTIVE;
            }
            pending_save=0u;
            if(game.game_over==ST_CAREER_PENDING_DEFEAT &&
                st_career_finish(&game,&scores,ST_CAREER_DEFEAT)){
                save_result();
            }
            page=game.game_over ? PAGE_ENDING :
                (game.encounter.active ? PAGE_ENCOUNTER : PAGE_HUB);
            good=0;menu_item=0;tab_sell=0;ship_menu=0;ship_feedback=255;
            gear_category=gear_item=sell_category=gear_slot=0u;
            enc_choice=0u;enc_good=0u;enc_feedback=ST_ENC_OUTCOME_ADVANCED;
            jump_mode=map_local=0u;tracked_world=ST_SYSTEMS;
            if(!game.game_over)target=game.current;
            if(page==PAGE_HUB)maybe_service_tip();
#ifdef ST_UI_FONT_PREVIEW
            if(page==PAGE_HUB)terminal_report_roundtrip=ST_HUB_RETAIN_EMPHASIS;
#endif
            /* Include the first restored screen in the loading interval.
             * The main loop cannot sample another action until this returns.
             * Failed recovery still exits turbo before drawing the title. */
#ifdef ST_RESUME_DRAW_REFERENCE
            loading_speed(0u);
            draw();
#else
            draw();
            loading_speed(0u);
#endif
        }
        return;
    }
    if(page==PAGE_SLOT_SELECT){
        if(key & J_B){page=PAGE_TITLE;draw();return;}
        if(key & J_UP)slot_cursor=slot_cursor?slot_cursor-1u:ST_SAVE_CAREERS-1u;
        else if(key & J_DOWN)slot_cursor=(uint8_t)((slot_cursor+1u)%ST_SAVE_CAREERS);
        else if(key & J_A){
            if(slot_cursor!=st_sram_selected_slot()){
                (void)st_sram_select_slot(slot_cursor);
                pending_save=0u;
                saved_game_status=st_sram_load_status_scores(&scores);resume_failed=0u;
                /* Do not inherit another player's unsaved commander setup. */
                setup_selection=0u;setup_difficulty=2u;
                memset(setup_skills,5,sizeof(setup_skills));
                setup_name[0]=0;
            }
            page=PAGE_TITLE;
        }
        draw();return;
    }
    if(page==PAGE_FLIGHT_HELP){
        uint8_t result=st_flight_help_key(&game,key);
        if(result==1u)page=help_return;
        else if(result==2u)mark_dirty();
        draw();return;
    }
    if(page==PAGE_RESTART){
        if(key & J_B){page=restart_origin;draw();}
        else if(key & (J_A|J_START))start_new();
        return;
    }
    if(page==PAGE_NAME){
        uint8_t result=st_name_editor_key(setup_name,key);
        if(result==ST_NAME_STAY)return;
        if(result==ST_NAME_EXIT)page=PAGE_SETUP;
        draw();return;
    }
    if(page==PAGE_SETUP){
        uint8_t previous=setup_selection,old_remaining=setup_points_remaining(),
                old_difficulty=setup_difficulty,remaining;
        if(key & J_SELECT){st_name_editor_begin(ticks);page=PAGE_NAME;draw();return;}
        if(key & J_B){page=PAGE_TITLE;draw();return;}
        if(key & J_UP)setup_selection=setup_selection?setup_selection-1u:4u;
        if(key & J_DOWN)setup_selection=(uint8_t)((setup_selection+1u)%5u);
        if(setup_selection<4u){
            if((key & J_LEFT) && setup_skills[setup_selection]>1u)setup_skills[setup_selection]--;
            if((key & J_RIGHT) && setup_skills[setup_selection]<10u &&
                setup_points_remaining()>0u)setup_skills[setup_selection]++;
        }else{
            if((key & J_LEFT) && setup_difficulty>0u)setup_difficulty--;
            if((key & J_RIGHT) && setup_difficulty<4u)setup_difficulty++;
        }
        remaining=setup_points_remaining();
        if((key & (J_A|J_START)) && remaining==0u){
            request_new();return;
        }
        if(previous!=setup_selection || remaining!=old_remaining || old_difficulty!=setup_difficulty)
            st_update_setup(setup_skills,setup_difficulty,previous,setup_selection,remaining,old_remaining);
        return;
    }
    if(page==PAGE_ENDING || page==PAGE_RANKINGS){
        if(page==PAGE_ENDING && (key & J_START)){
            request_new();
            return;
        }
        if(key & (J_A|J_B|J_START)){
            if(page==PAGE_RANKINGS)st_sram_load_scores(&scores);
            page=page==PAGE_ENDING && (key & J_A) ? PAGE_RANKINGS : PAGE_TITLE;
            draw();
        }
        return;
    }
    if(page==PAGE_STATS){if(key & J_B){page=PAGE_CAREER;draw();}return;}
    if(page==PAGE_CAREER || page==PAGE_RETIRE){
        if(page==PAGE_CAREER && (key & J_RIGHT)){page=PAGE_STATS;draw();return;}
        if(key & J_B)page=page==PAGE_CAREER ? PAGE_HUB : PAGE_CAREER;
        else if(page==PAGE_CAREER && (key & J_SELECT)){quest_return=page;quest_page=0u;page=PAGE_QUEST_LOG;}
        else if(key & J_A){
            if(page==PAGE_CAREER)page=PAGE_RETIRE;
            else if(st_career_finish(&game,&scores,ST_CAREER_RETIRED)){
                save_result();
                page=PAGE_ENDING;
            }
        }
        draw();
        return;
    }
    if(page==PAGE_ENCOUNTER){
        uint8_t actions[4],count,act,i;
        if(key & J_START){
            save_active();
            draw();return;
        }
        if(enc_confirm && (key & J_B)){enc_confirm=0u;draw();return;}
        if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT))enc_confirm=0u;
        count=st_game_encounter_options(&game,actions,&enc_good);
        if(enc_choice>=count)enc_choice=0u;
        if(key & J_UP)enc_choice=enc_choice ? enc_choice-1u : count-1u;
        if(key & J_DOWN)enc_choice=(uint8_t)((enc_choice+1u)%count);
        if((key & (J_UP|J_DOWN|J_LEFT|J_RIGHT)) && enc_feedback!=ST_ENC_OUTCOME_STILL_FIGHTING)
            enc_feedback=ST_ENC_OUTCOME_ADVANCED;
        act=actions[enc_choice];
        if((act==ST_ENC_ACTION_JETTISON || act==ST_ENC_ACTION_PLUNDER) && (key & (J_LEFT|J_RIGHT)))
            (void)st_game_encounter_select_good(&game,act,(key & J_RIGHT)!=0u,1u,&enc_good);
        if(key & (J_A|J_B|J_SELECT)){
            /* A on the selected action is one round. Shortcut SELECT/B
             * starts opted-in repetition; confirmation preserves intent. */
            if(!enc_confirm)enc_one=(uint8_t)!!((key&J_A) && !(key&(J_B|J_SELECT)));
            if(enc_confirm){
                if(!(key & J_A)){draw();return;}
                act=enc_confirm-1u;
            }else{
                if(key & J_B){
                    act=st_game_encounter_back_action(actions,count);
                    if(act==ST_ENC_ACTION_NO_SHORTCUT){draw();return;}
                }else if(key & J_SELECT){
                    i=st_game_encounter_action_index(actions,count,ST_ENC_ACTION_ATTACK);
                    if(i==ST_ENC_ACTION_NO_SHORTCUT){st_audio_play(ST_AUDIO_CANCEL);return;}
                    act=ST_ENC_ACTION_ATTACK;
                }
                if(st_game_encounter_needs_confirmation(&game,act)){
                    enc_confirm=act+1u;
                    for(i=0u;i<count;i++)if(actions[i]==act){enc_choice=i;break;}
                    draw();return;
                }
            }
            enc_confirm=0u;
            if((act==ST_ENC_ACTION_JETTISON || act==ST_ENC_ACTION_PLUNDER) && st_game_encounter_select_good(&game,act,1u,0u,&enc_good)){
                dumping=act==ST_ENC_ACTION_PLUNDER?3u:2u;quantity=1u;page=PAGE_TRADE;
                draw();return;
            }
            if(act==ST_ENC_ACTION_BUY || act==ST_ENC_ACTION_SELL){
                dumping=act==ST_ENC_ACTION_BUY?4u:5u;quantity=max_trade_quantity()?1u:0u;page=PAGE_TRADE;
                draw();return;
            }
            resolve_encounter_action(act);
        }else if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT)){
            /* Browsing is not a combat round: retain art, gauges and last hit. */
            st_draw_encounter_menu(&game,enc_feedback,&enc_choice,&enc_good,enc_confirm,1u);
            return;
        }
        draw();return;
    }
    if(page==PAGE_SERVICE_TIP){
        /* Default Yes; B always declines. Only a new explicit A can opt in. */
        if(key & (J_A|J_B)){
            st_service_tip_answer(&game,st_service_tip_pending(&game),(uint8_t)(!(key&J_B)&&tip_yes));
            mark_dirty();tip_yes=1u;
            if(!st_service_tip_pending(&game)){st_clear_service_tip();page=tip_return;}
        }else if(key & (J_UP|J_LEFT))tip_yes=1u;
        else if(key & (J_DOWN|J_RIGHT))tip_yes=0u;
        draw();return;
    }
    /* Normal map START switches scale; the global save shortcut
     * otherwise keeps its original behavior (including singularity). */
    if((key & J_START) && !(page==PAGE_MAP && !jump_mode)){save_active();
        page=game.encounter.active?PAGE_ENCOUNTER:PAGE_HUB;dumping=0u;draw();return;
    }
    if(page==PAGE_HUB){
        if(key & J_B){enter_port_map(1u);draw();return;}
        if(key & (J_UP|J_DOWN|J_A))enc_feedback=ST_ENC_OUTCOME_ADVANCED;
        if(key & J_UP)menu_item=menu_item?menu_item-1:HUB_ITEMS-1u;
        if(key & J_DOWN)menu_item=(uint8_t)((menu_item+1u)%HUB_ITEMS);
        if(key & (J_A|J_LEFT|J_RIGHT)){
            if(key & J_LEFT)menu_item=0u;
            else if(key & J_RIGHT)menu_item=1u;
            page=menu_pages[menu_item];
            if(page==PAGE_MAP)enter_port_map(0u);
            if(page==PAGE_BANK)bank_feedback=0u;
            if(page==PAGE_SERVICE){service_choice=2u;service_return=PAGE_HUB;service_done=0u;}
        }else if(key & J_SELECT){
#ifdef ST_HUB_RESIDENT_REFERENCE
            terminal_report_roundtrip=ST_HUB_FULL_SCENE(game.galaxy.systems[game.current].market.tech);
#endif
            page=PAGE_PORT_REPORT;
        }
    }else if(page==PAGE_PORT_REPORT){
        if(key & J_B)page=PAGE_HUB;
        else if(key & J_RIGHT){quest_return=page;quest_page=0u;page=PAGE_QUEST_LOG;}
        else if(key & J_UP){flight_option=0u;page=PAGE_FLIGHT_OPTIONS;}
        else if(key & J_SELECT){
            news_index=0u;news_feedback=ST_TRADE_NONE;page=PAGE_NEWS;
            if((game.preferences&ST_PREF_NEWS_AUTO) && !game.news_paid){
                news_feedback=st_news_buy(&game);
                if(news_feedback==ST_TRADE_OK)mark_dirty();
            }
        }
        else if(key & J_LEFT){roster_selected=roster_confirm=0u;roster_feedback=ST_TRADE_NONE;page=PAGE_ROSTER;}
        else if((key & J_A) && st_campaign_event(&game)!=ST_EVENT_NONE){
            campaign_feedback=255u;page=PAGE_SPECIAL;
        }
    }else if(page==PAGE_FLIGHT_OPTIONS){
        if(key & J_SELECT){
            help_return=PAGE_FLIGHT_OPTIONS;st_flight_help_begin(1u);page=PAGE_FLIGHT_HELP;
        }else if(key & J_B)page=PAGE_PORT_REPORT;
        else if(key & J_UP)flight_option=flight_option?flight_option-1u:ST_PREF_COUNT;
        else if(key & J_DOWN)flight_option=(uint8_t)((flight_option+1u)%(ST_PREF_COUNT+1u));
        else if(flight_option==ST_PREF_COUNT){
            uint8_t previous=game.leave_empty;
            if((key & J_LEFT) && game.leave_empty)--game.leave_empty;
            else if((key & J_RIGHT) && game.leave_empty<ST_LEAVE_EMPTY_MAX)++game.leave_empty;
            else if(key & J_A)game.leave_empty=0u;
            if(game.leave_empty!=previous){mark_dirty();st_update_flight_option(&game,flight_option);}
            return;
        }else if(flight_option==ST_PREF_COUNT-1u && (key & (J_LEFT|J_RIGHT))){
            st_game_cycle_auto_speed(&game,(key & J_RIGHT)!=0u);
            mark_dirty();st_update_flight_option(&game,flight_option);return;
        }else if(key & J_A){
            game.preferences^=(uint16_t)(1u<<flight_option);mark_dirty();
            if(flight_option<2u && (game.preferences&(1u<<flight_option)))
                st_service_tip_answer(&game,flight_option+1u,1u);
            st_update_flight_option(&game,flight_option);return;
        }
    }else if(page==PAGE_ROSTER){
        if(roster_confirm){
            if(key & J_B)roster_confirm=0u;
            else if(key & J_A){
                roster_feedback=st_mercenary_dismiss(&game,(uint8_t)(roster_selected-1u));
                roster_confirm=0u;
                if(roster_feedback==ST_TRADE_OK){save_active();}
            }
        }else if(key & J_B)page=PAGE_PORT_REPORT;
        else if(key & J_UP){roster_selected=roster_selected?roster_selected-1u:2u;roster_feedback=ST_TRADE_NONE;}
        else if(key & J_DOWN){roster_selected=(uint8_t)((roster_selected+1u)%3u);roster_feedback=ST_TRADE_NONE;}
        else if(key & J_A){
            if(roster_selected){
                if(game.mercenaries.aboard[roster_selected-1u])roster_confirm=1u;
            }else{
                roster_feedback=st_mercenary_hire(&game,st_mercenary_offer(&game));
                if(roster_feedback==ST_TRADE_OK){save_active();}
            }
        }
    }else if(page==PAGE_NEWS){
        if(key & J_B)page=PAGE_PORT_REPORT;
        else if(!game.news_paid && (key & J_A)){
            news_feedback=st_news_buy(&game);
            if(news_feedback==ST_TRADE_OK)mark_dirty();
        }else if(game.news_paid){
            STNewsStory story;
            if((key & J_UP) && news_index)--news_index;
            else if((key & J_DOWN) && st_news_story(&game,(uint8_t)(news_index+1u),&story))++news_index;
        }
    }else if(page==PAGE_QUEST_LOG){
        if(key & J_B)page=quest_return;
        else if(key & J_SELECT){track_cursor=0u;page=PAGE_TRACK;}
        else if((key & J_UP) && quest_page)quest_page--;
        else if((key & J_DOWN) && quest_page+1u<quest_pages)quest_page++;
    }else if(page==PAGE_TRACK){
        if(st_tracking_key(&game,key,&track_cursor,&tracked_world)){
            ST_PRECACHE_VALIDATE();page=PAGE_QUEST_LOG;
        }
    }else if(page==PAGE_SPECIAL){
        if(key & J_B)page=PAGE_PORT_REPORT;
        else if((key & J_A) && campaign_feedback!=ST_TRADE_OK){
            if(st_campaign_event(&game)==ST_EVENT_MOON_CLAIM &&
               st_career_finish(&game,&scores,ST_CAREER_CHARTERED)){
                save_result();page=PAGE_ENDING;
#ifdef ST_MOON_FINALE_PREVIEW
                if(game.campaign.moon_bought && !st_cinematic_reduced_motion())page=PAGE_MOON_FINALE;
#endif
            }else{
                campaign_feedback=st_campaign_accept(&game);
                if(campaign_feedback==ST_TRADE_OK){
                    ST_PRECACHE_VALIDATE();
                    save_active();
                }
            }
        }
    }else if(page==PAGE_BANK){
        if(key & J_B)page=PAGE_HUB;
        else if(key & J_RIGHT){coverage_feedback=ST_TRADE_NONE;page=PAGE_COVERAGE;}
        else if(key & (J_UP|J_DOWN)){
            if(st_bank_edit_open(&game,&bank_edit,(uint8_t)((key & J_DOWN)!=0u)))page=PAGE_BANK_AMOUNT;
            else bank_feedback=3u;
        }
        else if(key & (J_A|J_SELECT)){
            uint32_t amount=0;
            if(key & J_A)amount=st_game_borrow(&game,500u);
            else amount=st_game_repay(&game,500u);
            bank_feedback=amount ? (key & J_A ? 1u : 2u) : 3u;
            if(amount)mark_dirty();
        }
#ifndef ST_BANK_LEDGER_REFERENCE
        if(page==PAGE_BANK){
            st_refresh_bank(&game,bank_feedback);
            return;
        }
#endif
    }else if(page==PAGE_BANK_AMOUNT){
        if(key & J_B)page=PAGE_BANK;
        else if(key & J_A){
            bank_feedback=st_bank_edit_commit(&game,&bank_edit);
            if(bank_feedback)mark_dirty();
            page=PAGE_BANK;
        }else {st_bank_edit_key(&bank_edit,key);return;}
    }else if(page==PAGE_COVERAGE){
        if(key & J_B)page=PAGE_BANK;
        else if(key & J_A){
            if(game.services.escape_pod)coverage_feedback=st_recovery_toggle_insurance(&game);
            else coverage_feedback=st_recovery_buy_pod(&game);
            if(coverage_feedback==ST_TRADE_OK){save_active();}
        }
    }else if(page==PAGE_MARKET){
        if(key & J_UP)good=good?good-1:ST_GOODS-1;
        if(key & J_DOWN)good=(uint8_t)((good+1u)%ST_GOODS);
        if(key & (J_LEFT|J_RIGHT))tab_sell^=1u;
        if(key & J_B)page=PAGE_HUB;
        else if((key & J_SELECT) && tab_sell){
            if(st_game_dump_limit(&game,good)){dumping=1u;quantity=1u;page=PAGE_TRADE;}
        }else if(key & J_SELECT)tab_sell=1u;
        else if(key & J_A){
           dumping=0u;
           if(max_trade_quantity()>0){quantity=1;page=PAGE_TRADE;}
        }
    }else if(page==PAGE_TRADE){
        uint8_t previous=quantity;
        limit=max_trade_quantity();
        quantity=st_ui_quantity(quantity,limit,0);
        if(key & (J_B|J_A)){
           if(dumping>=4u){
               if((key & J_A) && !(key & J_B) && limit && quantity)
                   enc_feedback=st_game_encounter_trade_amount(&game,dumping==4u?ST_ENC_ACTION_BUY:ST_ENC_ACTION_SELL,enc_good,quantity);
               else enc_feedback=st_game_encounter_action(&game,ST_ENC_ACTION_IGNORE);
               dumping=0u;enc_choice=0u;
               if(game.game_over){
                   (void)st_career_finish(&game,&scores,ST_CAREER_DEFEAT);
                   save_result();page=PAGE_ENDING;
               }else{
                   if(enc_feedback!=ST_ENC_OUTCOME_INVALID && !game.encounter.active)save_active();
                   page=game.encounter.active?PAGE_ENCOUNTER:PAGE_HUB;
               }
               draw();return;
           }
           if((key & J_A) && !(key & J_B) && limit && quantity>0){
              uint8_t rc;
              if(dumping>=2u){
                  enc_feedback=dumping==2u?st_game_encounter_jettison(&game,enc_good,quantity):
                      st_game_encounter_plunder(&game,enc_good,quantity);
                  if(enc_feedback!=ST_ENC_OUTCOME_INVALID && !game.encounter.active)save_active();
              }else{
                  if(dumping==1u)rc=st_game_dump(&game,good,quantity);
#ifdef ST_ACHIEVEMENT_REVIEW
                  else rc=st_ach_live_trade(&game,good,quantity,tab_sell);
#else
                  else if(tab_sell)rc=st_game_sell(&game,good,quantity);
                  else rc=st_game_buy(&game,good,quantity);
#endif
                  if(rc==ST_TRADE_OK)mark_dirty();
              }
           }
           page=dumping>=2u?PAGE_ENCOUNTER:PAGE_MARKET;dumping=0u;
        }else if(key & J_SELECT)quantity=st_ui_quantity_toggle_max(quantity,limit);
        else{
            if(key & J_UP)quantity=st_ui_quantity(quantity,limit,1);
            if(key & J_DOWN)quantity=st_ui_quantity(quantity,limit,-1);
            if(key & J_RIGHT)quantity=st_ui_quantity(quantity,limit,5);
            if(key & J_LEFT)quantity=st_ui_quantity(quantity,limit,-5);
        }
        if(page==PAGE_TRADE){
            if(previous!=quantity)st_draw_trade_values(&game,dumping>=2u?enc_good:good,(uint8_t)(dumping==5u || (!dumping && tab_sell)),quantity,limit,1u,trade_price());
            return;
        }
    }else if(page==PAGE_MAP){
        uint8_t previous_target=target,previous_mode=jump_mode;
        if(key & J_B){
            if(map_local)st_hide_local_chart();
            page=PAGE_HUB;jump_mode=map_local=0u;
        }
        else if((key & J_START) && !jump_mode){
            if(map_local)st_hide_local_chart();
            map_local^=1u;draw();return;
        }
        else if(key & J_SELECT){
            if(map_local){st_hide_local_chart();map_local=0u;}
            jump_mode=st_map_view_next(jump_mode,game.experiment_status==ST_EX_READY);
            if(!route_target(game.current,target)){target=game.current;choose_target(1);}
            draw();return;
        }
        else if(key & J_UP)choose_target(0);
        else if(key & J_DOWN)choose_target(1);
        else if(key & (J_LEFT|J_RIGHT)){
            if(jump_mode){
                uint8_t count=10u;
                while(count--)choose_target((key & J_RIGHT)!=0u);
            }else target=st_map_next_quest(&game,target,(key & J_RIGHT)!=0u);
        }
        else if((key & J_A) && route_target(game.current,target)){
            if(map_local)st_hide_local_chart();
            warp_error=ST_TRADE_OK;page=PAGE_WARP;
        }
        if(page==PAGE_MAP && jump_mode==previous_mode){
            if(target!=previous_target){
                if(map_local)st_move_local_target(&game,target);
                else st_move_galaxy_target(&game,target,jump_mode,tracked_world);
            }
            return;
        }
    }else if(page==PAGE_AVERAGE){
        if(key & J_B)page=PAGE_WARP;
        else if(key & (J_A|J_LEFT|J_RIGHT)){average_difference^=1u;game.preferences^=ST_PREF_PRICE_DIFF;mark_dirty();}
    }else if(page==PAGE_WARP){
        if(key & J_B)page=PAGE_MAP;
        else if(key & J_SELECT){average_difference=(uint8_t)((game.preferences&ST_PREF_PRICE_DIFF)!=0u);page=PAGE_AVERAGE;}
        else if(key & J_A){
            uint8_t rc;
#ifndef ST_HUB_RESIDENT_REFERENCE
            /* Quiet voyages may skip the arrival draw completely. */
            terminal_report_roundtrip=0u;
#endif
#if defined(ST_LOCAL_CACHE_ENABLED) && !defined(ST_LOCAL_PRECACHE_PREVIEW)
            st_local_cache_reset();
#endif
#ifdef ST_ACHIEVEMENT_REVIEW
            rc=st_ach_live_travel(&game,target,jump_mode,warp_error==ST_TRAVEL_WILD_UNARMED);
#else
            rc=warp_error==ST_TRAVEL_WILD_UNARMED ? st_game_travel_dismiss_wild(&game,target,jump_mode) :
                jump_mode ? st_game_singularity(&game,target) : st_game_travel(&game,target);
#endif
            if(rc==ST_TRADE_OK){
#ifdef ST_MAP_VISIT_CACHE
                st_map_visit_reset();
#endif
#if defined(ST_LOCAL_CACHE_ENABLED) && defined(ST_LOCAL_PRECACHE_PREVIEW)
                st_local_cache_reset();
#endif
                if(game.game_over){
                    (void)st_career_finish(&game,&scores,ST_CAREER_DEFEAT);
                    save_result();
                    page=PAGE_ENDING;draw();return;
                }
                jump_mode=map_local=0u;
                page=game.encounter.active?PAGE_ENCOUNTER:PAGE_HUB;
                enc_choice=0u;enc_good=0u;enc_feedback=ST_ENC_OUTCOME_ADVANCED;
                target=game.current;
                /* Save the generated voyage/contact before player input. */
                save_active();
                drawn_encounter_round=0;
                st_audio_play(ST_AUDIO_WARP);
                arrival_frames=st_cinematic_reduced_motion() ? 0u : ST_CINEMATIC_DURATION;
            }
            else if(rc==ST_TRAVEL_DEBT_LIMIT || rc==ST_TRAVEL_NO_FUNDS || rc==ST_TRAVEL_WILD_UNARMED){warp_error=rc;page=PAGE_WARP;}
            else page=PAGE_MAP; /* failed travel leaves all state intact */
        }
    }else if(page==PAGE_SHIP){
        if(key & J_UP)ship_menu=ship_menu?ship_menu-1u:ship_item_count()-1u;
        if(key & J_DOWN)ship_menu=(uint8_t)((ship_menu+1u)%ship_item_count());
        if(key & J_B){page=PAGE_HUB;ship_feedback=255;}
        else if(key & J_RIGHT){service_choice=2u;service_return=PAGE_SHIP;service_done=0u;page=PAGE_SERVICE;}
        else if(key & J_SELECT){gear_return=page;page=PAGE_EQUIPMENT_OVERVIEW;}
        else if(key & J_A){
            ship_feedback=255;
            if(ship_menu==0u)ship_feedback=st_game_refuel(&game,st_game_fuel_tanks(&game));
            else if(ship_menu==1u)ship_feedback=st_game_repair(&game,65535u);
            else if(ship_menu==2u){chosen_ship=game.ship_type<ST_BUYABLE_SHIPS?game.ship_type:ST_SHIP_GNAT;ship_details=0u;page=PAGE_SHIP_LIST;}
            else if(ship_menu==3u)page=PAGE_GEAR_LIST;
            else if(ship_menu==4u){sell_category=0u;gear_slot=0u;page=PAGE_GEAR_SELL;}
            else{
                for(crew_role=0u;crew_role<ST_CREW_ROLES;crew_role++)
                    if(st_crew_has_role(&game,crew_role))break;
                if(crew_role<ST_CREW_ROLES)page=PAGE_CREW;
            }
            if(ship_feedback==ST_TRADE_OK){
                ST_PRECACHE_VALIDATE();
                mark_dirty();
                if(ship_menu<2u){st_service_tip_note_manual(&game,ship_menu+1u);maybe_service_tip();}
            }
#ifndef ST_SERVICE_REDRAW_REFERENCE
            /* Combined direction+A can change the selected row; use
             * full redraw for that input, keeping original action order. */
            if(page==PAGE_SHIP && ship_menu<2u && !(key & (J_UP|J_DOWN))){
                st_refresh_shipyard(&game,ship_menu,ship_feedback);
                return;
            }
#endif
        }
    }else if(page==PAGE_SERVICE){
        uint8_t changed=0u;
        if(key & J_B)page=service_return;
        else if(key & J_UP){service_choice=service_choice?service_choice-1u:2u;service_done=0u;}
        else if(key & J_DOWN){service_choice=(uint8_t)((service_choice+1u)%3u);service_done=0u;}
        else if(key & J_A){
            if((changed=st_game_service_apply(&game,service_choice+1u))){
                ST_PRECACHE_VALIDATE();mark_dirty();service_done=1u;maybe_service_tip();
            }
        }
#ifndef ST_SERVICE_REDRAW_REFERENCE
        if(page==PAGE_SERVICE){
            st_refresh_service(&game,service_choice,service_done,changed);
            return;
        }
#endif
    }else if(page==PAGE_EQUIPMENT_OVERVIEW){
        if(key & J_B)page=gear_return;
    }else if(page==PAGE_CREW){
        if(key & (J_UP|J_DOWN))ship_feedback=255;
        if(key & J_UP)crew_role=crew_role ? (uint8_t)(crew_role-1u) : ST_CREW_ROLES-1u;
        if(key & J_DOWN)crew_role=(uint8_t)((crew_role+1u)%ST_CREW_ROLES);
        if(key & J_B){page=PAGE_SHIP;ship_feedback=255;}
        else if(key & J_A){
            ship_feedback=st_crew_dismiss(&game,crew_role);
            if(ship_feedback==ST_TRADE_OK){
                save_active();
                if(!game.services.crew_roles){ship_menu=0u;page=PAGE_SHIP;}
            }
        }
    }else if(page==PAGE_SHIP_LIST){
        if(key & J_UP)chosen_ship=chosen_ship?chosen_ship-1u:ST_BUYABLE_SHIPS-1u;
        if(key & J_DOWN)chosen_ship=(uint8_t)((chosen_ship+1u)%ST_BUYABLE_SHIPS);
        if(key & J_B)page=PAGE_SHIP;
        else if(key & J_SELECT)ship_details^=1u;
        else if(key & J_A && chosen_ship!=game.ship_type){
            ship_keep=st_game_ship_transfer_mask(&game,chosen_ship);page=PAGE_SHIP_CONFIRM;
        }
    }else if(page==PAGE_SHIP_CONFIRM){
        if(key & J_B)page=PAGE_SHIP_LIST;
        else if(key & (J_LEFT|J_RIGHT)){
            uint8_t available=st_game_ship_transfer_mask(&game,chosen_ship);
            do{ship_keep=(uint8_t)((ship_keep+(key & J_RIGHT ? 1u : 7u))&7u);}while(ship_keep&~available);
        }else if(key & J_A){
            ship_feedback=st_game_purchase_ship_selected(&game,chosen_ship,ship_keep);
            if(ship_feedback==ST_TRADE_OK){
                ST_PRECACHE_VALIDATE();
                save_active();
                /* Map entry revalidates the remembered destination. */
                page=PAGE_SHIP;
            }else page=PAGE_SHIP_LIST;
        }
    }else if(page==PAGE_GEAR_LIST){
        if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT))ship_feedback=255u;
        if(key & J_LEFT)gear_category=gear_category?gear_category-1u:2u,gear_item=0u;
        if(key & J_RIGHT)gear_category=(uint8_t)((gear_category+1u)%3u),gear_item=0u;
        if(key & J_UP)gear_item=gear_item?gear_item-1u:(uint8_t)(item_count()-1u);
        if(key & J_DOWN)gear_item=(uint8_t)((gear_item+1u)%item_count());
        if(key & J_B)page=PAGE_SHIP;
        else if(key & J_SELECT){gear_return=page;page=PAGE_EQUIPMENT_OVERVIEW;}
        else if((key & J_A) && st_game_equipment_buy_status(&game,gear_category,gear_item)==ST_TRADE_OK)page=PAGE_GEAR_CONFIRM;
        else if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT)){
            st_draw_equipment_buy(&game,gear_category,gear_item,0u,ship_feedback,
                (key & (J_LEFT|J_RIGHT))?2u:1u);return;
        }
    }else if(page==PAGE_GEAR_CONFIRM){
        if(key & J_B)page=PAGE_GEAR_LIST;
        else if(key & J_A){
            ship_feedback=st_game_buy_equipment(&game,gear_category,gear_item);
            if(ship_feedback==ST_TRADE_OK){ST_PRECACHE_VALIDATE();save_active();}
            page=PAGE_GEAR_LIST;
        }
    }else if(page==PAGE_GEAR_SELL){
        if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT))ship_feedback=255u;
        if(key & J_LEFT)sell_category=sell_category?sell_category-1u:2u,gear_slot=0u;
        if(key & J_RIGHT)sell_category=(uint8_t)((sell_category+1u)%3u),gear_slot=0u;
        if(key & J_UP)gear_slot=gear_slot?gear_slot-1u:ST_SLOTS-1u;
        if(key & J_DOWN)gear_slot=(uint8_t)((gear_slot+1u)%ST_SLOTS);
        if(key & J_B)page=PAGE_SHIP;
        else if(key & J_SELECT){gear_return=page;page=PAGE_EQUIPMENT_OVERVIEW;}
        else if(key & J_A){
            uint32_t refund;
            if(st_game_equipment_sell_quote(&game,sell_category,gear_slot,&refund)==ST_TRADE_OK)
                page=PAGE_GEAR_SELL_CONFIRM;
        }else if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT)){
            st_draw_equipment_sell(&game,sell_category,gear_slot,0u,ship_feedback,1u);return;
        }
    }else if(page==PAGE_GEAR_SELL_CONFIRM){
        if(key & J_B)page=PAGE_GEAR_SELL;
        else if(key & J_A){
            ship_feedback=st_game_sell_equipment(&game,sell_category,gear_slot);
            if(ship_feedback==ST_TRADE_OK){ST_PRECACHE_VALIDATE();save_active();}
            page=PAGE_GEAR_SELL;
        }
    }
    draw();
}
/* Explicit allowlist: no repeated tab toggles, combat shortcuts, or
 * confirmation-screen actions. Modal roster dismissal disables navigation. */
static uint8_t repeat_mask(void){
    if(arrival_frames)return 0u;
    if(page==PAGE_FLIGHT_HELP)return st_practice_repeat();
    if(page==PAGE_TRADE || page==PAGE_BANK_AMOUNT || page==PAGE_NAME || page==PAGE_GEAR_LIST || page==PAGE_GEAR_SELL ||
       page==PAGE_SETUP || (page==PAGE_ENCOUNTER && !enc_auto && !enc_confirm) ||
       (page==PAGE_FLIGHT_OPTIONS && flight_option==ST_PREF_COUNT) ||
       page==PAGE_MAP)
        return J_UP|J_DOWN|J_LEFT|J_RIGHT;
    if(page==PAGE_HUB || page==PAGE_MARKET ||
       page==PAGE_SERVICE || page==PAGE_SHIP || page==PAGE_SHIP_LIST || page==PAGE_SLOT_SELECT ||
       page==PAGE_CREW || page==PAGE_FLIGHT_OPTIONS || page==PAGE_QUEST_LOG || page==PAGE_TRACK ||
       (page==PAGE_ROSTER && !roster_confirm) || (page==PAGE_NEWS && game.news_paid))
        return J_UP|J_DOWN;
    return 0u;
}
/* Save-and-exit belongs to the live, landed career, not to a particular
 * menu. Explicit page allowlist prevents stale game data on the title,
 * setup, rankings or result screens from arming the gesture. */
static uint8_t port_exit_allowed(void){
    if(saved_game_status!=ST_SAVE_ACTIVE || arrival_frames || enc_auto ||
       game.encounter.active || game.encounter.arrival_pending || game.game_over)
        return 0u;
    switch(page){
    case PAGE_HUB:case PAGE_MARKET:case PAGE_TRADE:
    case PAGE_MAP:case PAGE_WARP:case PAGE_AVERAGE:
    case PAGE_SHIP:case PAGE_SHIP_LIST:case PAGE_SHIP_CONFIRM:
    case PAGE_GEAR_LIST:case PAGE_GEAR_CONFIRM:case PAGE_GEAR_SELL:case PAGE_GEAR_SELL_CONFIRM:
    case PAGE_BANK:case PAGE_BANK_AMOUNT:case PAGE_COVERAGE:
    case PAGE_CAREER:case PAGE_RETIRE:case PAGE_STATS:
    case PAGE_PORT_REPORT:case PAGE_CREW:case PAGE_SPECIAL:
    case PAGE_QUEST_LOG:case PAGE_NEWS:case PAGE_ROSTER:case PAGE_TRACK:
    case PAGE_FLIGHT_OPTIONS:case PAGE_EQUIPMENT_OVERVIEW:
    case PAGE_SERVICE:case PAGE_SERVICE_TIP:
        return 1u;
    case PAGE_FLIGHT_HELP:
        return help_return!=PAGE_TITLE && !st_practice_active();
    default:return 0u;
    }
}
void st_main_loop(void) ST_MAIN_BANKED {
    DISPLAY_ON;
#if defined(ST_ALWAYS_DOUBLE_SPEED) && defined(ST_FORCE_NORMAL_SPEED)
#error Conflicting CPU clock policies
#endif
#ifdef ST_ALWAYS_DOUBLE_SPEED
    loading_speed(1u);
#endif
    st_audio_init();
    st_sram_restore_selected_slot();
    st_restore_cartridge_options();
    saved_game_status=st_sram_load_status_scores(&scores);
#ifdef ST_UI_FONT_PREVIEW
    st_load_ui_font();
#endif
    draw();
    st_audio_play(ST_AUDIO_TITLE);
    while(1){
        uint8_t keys,hit,port_start,training=0u;
#if defined(ST_LOCAL_CACHE_ENABLED) && defined(ST_LOCAL_PRECACHE_PREVIEW)
        uint8_t arrival_before=arrival_frames,save_due;
#endif
        wait_vbl_done();
        st_audio_tick();
        ++ticks;
        keys=joypad();
#ifdef ST_ACHIEVEMENT_REVIEW
        /* The overlay restores the HUD before any input can change pages.
         * Acknowledgment uses the ordinary dirty-save timer. */
        if(page==PAGE_HUB && st_ach_live_notice_gb(&game,(uint8_t)(!keys && !arrival_frames && !pending_save && saved_game_status==ST_SAVE_ACTIVE)))mark_dirty();
#endif
        hit=st_ui_input(&ui_input,keys,repeat_mask());
        port_start=ST_PORT_START_PASS;
        if(port_start_held || (hit&J_START))
            port_start=st_ui_port_start(&port_start_held,keys,hit,port_exit_allowed(),J_START);
        if(port_start!=ST_PORT_START_PASS){
            /* Consume the entire gesture before dispatch, including a
             * START held through the title transition. No duplicate save. */
            if(port_start==ST_PORT_START_EXIT){
                st_audio_play(ST_AUDIO_CONFIRM);
                if(page==PAGE_MAP && map_local)st_hide_local_chart();
                /* Unconfirmed quantities, purchases, travel and retirement
                 * are menu proposals only; save the actual career. */
                save_active();
                page=PAGE_TITLE;draw();
                st_ui_disarm(&ui_input);
            }else if(port_start==ST_PORT_START_TAP){
                if(page==PAGE_HUB){
                    st_audio_play(ST_AUDIO_CONFIRM);
                    save_active(); /* no unnecessary redraw */
                }else press(J_START); /* preserve the original context action */
                st_ui_disarm(&ui_input);
            }
        }else if(arrival_frames){
            --arrival_frames;
            if(!arrival_frames || (hit & (J_A|J_B))){
                arrival_frames=0;
                draw();
            }
        }
#ifdef ST_MOON_FINALE_PREVIEW
        else if(page==PAGE_MOON_FINALE){
            if(st_moon_finale_poll(hit)){
                page=PAGE_ENDING;draw();
                ui_input.last_keys=joypad();st_ui_disarm(&ui_input);
            }
        }
#endif
        else if(page==PAGE_ENCOUNTER && enc_auto){
            uint8_t decision=st_auto_poll(&game,enc_auto,keys,hit,&enc_feedback);
            if(decision==ST_AUTO_STOP){
                enc_auto=0u;draw();
                ui_input.last_keys=joypad();st_ui_disarm(&ui_input);
            }else if(decision==ST_AUTO_REVEAL){
                accept_encounter_action(enc_auto);
                if(enc_auto){
                    drawn_encounter_round=game.encounter.session.rounds;
                    st_cinematic_round(enc_last_action);
                    st_auto_begin(&game);
                }else draw();
                st_ui_disarm(&ui_input);
            }
        }else if(page==PAGE_FLIGHT_HELP && (training=st_practice_poll(keys,hit))){
            if(training==2u){draw();ui_input.last_keys=joypad();st_ui_disarm(&ui_input);}
        }else if(hit){
            uint8_t previous_page=page;
            press(hit);
            if(page!=previous_page || arrival_frames)st_ui_disarm(&ui_input);
        }
        /* The live buffer is private while automation is pending. */
#if defined(ST_LOCAL_CACHE_ENABLED) && defined(ST_LOCAL_PRECACHE_PREVIEW)
        save_due=(uint8_t)(pending_save==1u);
#endif
        if(!enc_auto && !training)idle_autosave(keys);
        st_cinematic_tick();
        if(page==PAGE_HUB && !arrival_frames)st_dock_fire_tick();
#if defined(ST_LOCAL_CACHE_ENABLED) && defined(ST_LOCAL_PRECACHE_PREVIEW)
        /* Input, music, actual save publication and combat win priority.
         * The dirty-save countdown itself is not work; useful idle ticks
         * in those five seconds are available for the chart. */
        if(!keys && !hit && !training && !save_due && port_start==ST_PORT_START_PASS){
            if(arrival_frames){
                /* Only a committed, fully resolved arrival; no encounter,
                 * auto-service pending, or late animation frame. */
                if(page==PAGE_HUB && saved_game_status==ST_SAVE_ACTIVE &&
                   !enc_auto && !pending_save && !game.encounter.active &&
                   !game.encounter.arrival_pending && !game.game_over)
                    st_local_precache_tick(&game,tracked_world,1u);
            }else if(!arrival_before && port_exit_allowed() &&
                     (page!=PAGE_MAP || !map_local) &&
                     (page!=PAGE_TRADE || dumping<2u))
                st_local_precache_tick(&game,tracked_world,0u);
        }
#endif
    }
}
