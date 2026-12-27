/* Screen renderer extracted from main.c to give the controller ROM bank room.
 * Space Trader 1.2.2 Copyright (C) 2000-2005 Pieter Spronck.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef __SDCC
#pragma bank 31
#endif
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
#include "ending_art.h"
#include "crew.h"
#include "main_game.h"
#include "audio.h"
#include "cinematic.h"
#include "menu_motion.h"
#include "hangar.h"
#include "hub_landscape.h"
#include "dock_hull.h"
#include "shipyard_ui.h"
#include "sram_gb.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "frontier_ui.h"
#include "pilot_ui.h"
#include "pod_ui.h"
#include "flight_loop.h"
#include "achievement_live.h"
#endif
#include "galaxy_render.h"
#include "local_chart.h"
#include "local_chart_cache.h"
#include "local_chart_prepare.h"
#include "trade_render.h"
#include "market_profit_ui.h"
#include "trade_dialog_ui.h"
#include "ui_controls.h"
#include "console_art.h"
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
#ifdef ST_MOON_FINALE_PREVIEW
#include "moon_finale.h"
#define PAGE_MOON_FINALE 47u
#endif

#include "main_screen.h"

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


/* Keep useful location context. Each screen owns its actual heading;
 * branding belongs to the title art and credits, not ordinary play. */
static void header(void){
    /* The report owns its full left-crest identity block. */
    if(st_main_page!=PAGE_PORT_REPORT){gotoxy(0,1);printf("%s",st_system_names[st_main_game.current]);}
}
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
    if(st_main_arrival_frames || st_main_page==PAGE_TITLE || st_main_page==PAGE_WARP || st_main_page==PAGE_ENCOUNTER || st_main_page==PAGE_ENDING)
        set_bkg_palette(0,1,palette_cinematic);
    else if(st_main_page==PAGE_SLOT_SELECT || st_main_page==PAGE_RANKINGS || st_main_page==PAGE_AVERAGE ||
            st_main_page==PAGE_HUB || st_main_page==PAGE_MAP || st_main_page==PAGE_PORT_REPORT || st_main_page==PAGE_ROSTER || st_main_page==PAGE_CREW || st_main_page==PAGE_SERVICE || st_main_page==PAGE_SERVICE_TIP ||
            (st_main_page>=PAGE_SHIP && st_main_page<=PAGE_GEAR_SELL_CONFIRM) || st_main_page==PAGE_EQUIPMENT_OVERVIEW)
        set_bkg_palette(0,1,palette_navigator);
    else set_bkg_palette(0,1,palette_classic);
}

/* Only sound controls the current panel handles. The caller still routes
 * the original key, including its existing B priority and save shortcuts. */
void st_main_menu_audio(uint8_t key) ST_MAIN_BANKED {
    switch(st_main_page){
    case PAGE_RETIRE:
        key&=J_A|J_B;break;
    case PAGE_STATS:
        key&=J_RIGHT|J_B;break;
    case PAGE_LIFETIME:
        key&=J_LEFT|J_B;break;
    case PAGE_CAREER:
        key&=J_A|J_B|J_RIGHT|J_SELECT;break;
    case PAGE_SLOT_SELECT:
        key&=J_UP|J_DOWN|J_A|J_B;break;
    case PAGE_SERVICE_TIP:
        key&=J_UP|J_DOWN|J_LEFT|J_RIGHT|J_A|J_B;break;
    case PAGE_SHIP_CONFIRM:
        key&=J_LEFT|J_RIGHT|J_A|J_B|J_START;break;
    case PAGE_SPECIAL:
        if(st_main_campaign_feedback==ST_TRADE_OK)key&=J_B|J_START;
        /* fall through */
    case PAGE_GEAR_CONFIRM:
    case PAGE_GEAR_SELL_CONFIRM:
    case PAGE_RESTART:
    case PAGE_ENDING:
    case PAGE_RANKINGS:
        key&=J_A|J_B|J_START;break;
#ifdef ST_ACHIEVEMENT_REVIEW
    case PAGE_LEGACY:
        key&=J_A|J_B|J_START;break;
    case PAGE_LEVEL_GUIDE:
        if(!(key&J_B) && key!=J_LEFT && key!=J_RIGHT && key!=J_A)return;
        break;
    case PAGE_BONUS_CONFIRM:
    case PAGE_CHALLENGE_CONFIRM:
        if(!(key&J_B) && key!=J_A)return;
        break;
#endif
    }
    if(key & J_B)st_audio_play(ST_AUDIO_CANCEL);
    else if(st_main_page==PAGE_SHIP_LIST && (key & J_SELECT))st_audio_play(ST_AUDIO_COMPARE);
    else if(key & (J_A|J_START|J_SELECT))st_audio_play(ST_AUDIO_CONFIRM);
    else if((key & (J_UP|J_DOWN|J_LEFT|J_RIGHT)) &&
        !(st_main_page==PAGE_SETUP && st_main_setup_selection<4u && (key==J_LEFT || key==J_RIGHT)))
        st_audio_play(ST_AUDIO_MOVE);
}

#ifdef ST_MARKET_TERMINAL_PREVIEW
/* Only consecutive completed terminal draws may share BG0 assets.
 * Any other draw (including quantity, title, or arrival) invalidates. */
static uint8_t market_terminal_resident;
#endif
static uint8_t yard_resident;
static uint8_t roster_resident;
void st_main_draw(void) ST_MAIN_BANKED {
    uint8_t direct_market=0u;
    uint8_t pending_result=(uint8_t)(st_main_page==PAGE_RESULT_UNSAVED ||
                                    st_main_page==PAGE_RESULT_DISCARD);
#ifdef ST_MARKET_TERMINAL_PREVIEW
    uint8_t terminal_resident=market_terminal_resident;
    market_terminal_resident=0u;
#endif
    /* Keep the originating quest card only while reviewing its map and
     * voyage. Travel, title, load/new career and every other exit end it.
     * This precedes all renderer early returns, including arrival art. */
#ifdef ST_ACHIEVEMENT_REVIEW
    if(st_main_page!=PAGE_AVERAGE && st_main_page!=PAGE_MARKET && st_main_page!=PAGE_TRADE &&
       st_main_page!=PAGE_SELL_ALL && st_main_page!=PAGE_BANK && st_main_page!=PAGE_BANK_AMOUNT && st_main_page!=PAGE_COVERAGE)
        st_market_from_route=0u;
    /* Debt and fuel shortcuts return to their original chart/review. */
    if(!st_market_from_route && st_main_page!=PAGE_BANK && st_main_page!=PAGE_BANK_AMOUNT &&
       st_main_page!=PAGE_COVERAGE && st_main_page!=PAGE_SERVICE && st_main_page!=PAGE_SERVICE_TIP)
#endif
    if(st_main_page!=PAGE_MAP && st_main_page!=PAGE_WARP && st_main_page!=PAGE_AVERAGE)
        st_main_quest_map_return=0u;
    /* The management visit may nest the fitted overview and sale quote.
     * Every other exit, including returning to Buy, ends its provenance. */
    if(st_main_page!=PAGE_GEAR_SELL && st_main_page!=PAGE_GEAR_SELL_CONFIRM &&
       st_main_page!=PAGE_EQUIPMENT_OVERVIEW)st_main_gear_manage_return=0u;
    /* Resolve after Continue and mission transitions. During an encounter
     * the destination can be temporarily unavailable, so retain its ID. */
    if(st_main_page==PAGE_HUB || st_main_page==PAGE_QUEST_LOG || st_main_page==PAGE_MAP){
        if(st_main_game.career_extension[ST_QUEST_PIN_BYTE]){
            st_main_tracked_world=st_map_pinned_world(&st_main_game);
            if(st_main_tracked_world==ST_SYSTEMS)st_main_game.career_extension[ST_QUEST_PIN_BYTE]=0u;
        }else st_main_tracked_world=ST_SYSTEMS;
    }
    /* Gear pages and installed equipment write patterns only to BG0.
     * Showroom art (generator limit <128) replaces low BG1
     * tiles. Reload those even on a successful trade to show the new hull.
     * Revoke ownership before any other renderer can return early. */
    if(yard_resident){
        if(st_main_arrival_frames)yard_resident=0u;
        else if(st_main_page==PAGE_SHIP_LIST || st_main_page==PAGE_SHIP_CONFIRM)
            yard_resident&=ST_YARD_RETAIN_HIGH;
        else if(st_main_page!=PAGE_SHIP && st_main_page!=PAGE_EQUIPMENT_OVERVIEW &&
                st_main_page!=PAGE_GEAR_LIST && st_main_page!=PAGE_GEAR_CONFIRM &&
                st_main_page!=PAGE_GEAR_SELL && st_main_page!=PAGE_GEAR_SELL_CONFIRM)
            yard_resident=0u;
    }
    if(st_main_page!=PAGE_MARKET && st_main_page!=PAGE_TRADE)st_main_market_profit=0u;
#ifdef ST_LOCAL_CACHE_ENABLED
#ifdef ST_LOCAL_PRECACHE_PREVIEW
    /* All landed views share the plan. Title/ending/encounter are
     * lifecycle boundaries; successful travel resets before arrival. */
    if(pending_result || st_main_page==PAGE_TITLE || st_main_page==PAGE_ENDING || st_main_page==PAGE_ENCOUNTER ||
       (st_main_page==PAGE_TRADE && st_main_dumping>=2u))st_local_cache_reset();
#else
    if(st_main_arrival_frames || (st_main_page!=PAGE_MAP && st_main_page!=PAGE_HUB &&
       st_main_page!=PAGE_WARP && st_main_page!=PAGE_AVERAGE))st_local_cache_reset();
#endif
#endif
    /* Route music by location and narrative state, not every redraw. */
    if(pending_result || st_main_arrival_frames || st_main_page==PAGE_FLIGHT_HELP)
        st_audio_set_scene(ST_MUSIC_NONE);
    else if(st_main_page==PAGE_ENDING || (st_main_page==PAGE_RESTART && st_main_restart_origin==PAGE_ENDING)
#ifdef ST_MOON_FINALE_PREVIEW
         || st_main_page==PAGE_MOON_FINALE
#endif
    )st_audio_set_scene(st_main_game.game_over==ST_CAREER_CHARTERED ? ST_MUSIC_VICTORY :
                        st_main_game.game_over==ST_CAREER_RETIRED ? ST_MUSIC_RETIREMENT : ST_MUSIC_DEFEAT);
    else if(st_main_page==PAGE_TITLE || st_main_page==PAGE_SETUP || st_main_page==PAGE_NAME ||
#ifdef ST_ACHIEVEMENT_REVIEW
            st_main_page==PAGE_NEW_GAME || st_main_page==PAGE_CHARTERS ||
            st_main_page==PAGE_NG_RANKINGS || st_main_page==PAGE_BONUS_CONFIRM || st_main_page==PAGE_CHALLENGE_CONFIRM || st_main_page==PAGE_LEVEL_GUIDE ||
#endif
            st_main_page==PAGE_RANKINGS || st_main_page==PAGE_SLOT_SELECT ||
            (st_main_page==PAGE_RESTART && (st_main_restart_origin==PAGE_TITLE || st_main_restart_origin==PAGE_SETUP)))
        st_audio_set_scene(ST_MUSIC_TITLE);
#ifdef ST_ACHIEVEMENT_REVIEW
    else if(st_main_page==PAGE_FRONTIER)
        st_audio_set_scene(st_main_game.frontier.foe?ST_MUSIC_ENCOUNTER:
                           st_desk.tab==FD_MAP?ST_MUSIC_NAVIGATION:
                           st_desk.tab==FD_STORY?ST_MUSIC_QUEST:ST_MUSIC_DOCK);
#endif
    else if(st_main_page==PAGE_ENCOUNTER || (st_main_page==PAGE_TRADE && st_main_dumping>=2u))
        st_audio_set_scene(ST_MUSIC_ENCOUNTER);
    else if(st_main_page==PAGE_MAP || st_main_page==PAGE_WARP || st_main_page==PAGE_AVERAGE)
        st_audio_set_scene(ST_MUSIC_NAVIGATION);
    else if(st_main_page==PAGE_SPECIAL)st_audio_set_scene(ST_MUSIC_QUEST);
    else st_audio_set_scene(ST_MUSIC_DOCK);
    if(!st_main_arrival_frames && st_main_page==PAGE_ENCOUNTER && !st_main_enc_auto &&
       st_draw_manual_round(&st_main_game,st_main_enc_feedback,&st_main_enc_choice,
           &st_main_enc_good,&st_main_drawn_encounter_round,st_main_enc_last_action))return;
    st_dock_fire_clear();
    st_cinematic_clear();
    st_menu_motion_begin();
    st_trade_render_clear();
    if(roster_resident){
        if(st_main_page==PAGE_ROSTER){
            st_draw_mercenary_roster(&st_main_game,st_main_roster_selected,st_main_roster_confirm,st_main_roster_feedback,1u);
            return;
        }
        /* Erase the old picture IDs before turning their cells back into
         * font cells. Otherwise one scan can expose the underlying ASCII. */
        roster_resident=0u;
        st_personnel_clear_art();
    }
    /* The full T7 renderer overwrites all visible map/attribute cells,
     * including blank HUD/footer cells. Do not erase them twice before
     * uploading the scene. Other pages keep their existing clear paths.
     */
    if(!st_main_arrival_frames && st_main_page==PAGE_HUB && ST_HUB_FULL_SCENE(st_main_game.galaxy.systems[st_main_game.current].market.tech)){
        uint8_t retained=st_main_terminal_report_roundtrip;
        st_main_terminal_report_roundtrip=0u;
        st_draw_hub(&st_main_game,st_main_menu_item,st_main_enc_feedback,retained);
#ifndef ST_HUB_RESIDENT_REFERENCE
        /* A completed full-scene draw establishes ownership again. */
        st_main_terminal_report_roundtrip=ST_HUB_RETAIN_SCENE|ST_HUB_RETAIN_EMPHASIS;
#endif
        return;
    }
#ifdef ST_HUB_RESIDENT_REFERENCE
    if(st_main_arrival_frames || st_main_page!=PAGE_PORT_REPORT)st_main_terminal_report_roundtrip=0u;
#else
    /* Market/icons, galactic map/gauges and report preserve BG1 scenery
     * and the BG0 emphasis range. Packed local maps still own BG1.
     * Invalidate before the direct local renderer below, not after it. */
    if(st_main_arrival_frames || st_main_game.encounter.active ||
       (st_main_page!=PAGE_PORT_REPORT && st_main_page!=PAGE_MARKET &&
        (st_main_page!=PAGE_TRADE || st_main_dumping>=2u) &&
        (st_main_page!=PAGE_MAP || st_main_map_local) &&
        st_main_page!=PAGE_WARP && st_main_page!=PAGE_AVERAGE))
        st_main_terminal_report_roundtrip=0u;
#endif
#if !defined(ST_LOCAL_REDRAW_REFERENCE) && !defined(ST_UI_CLEAR_REFERENCE)
    /* The local chart owns all 20x18 visible BG tiles and attributes:
     * its two HUD rows, complete raster/rails, and three footer rows.
     * Like the full spaceport, publish directly rather than erase both
     * planes and draw a generic heading/palette that it replaces.
     * Keep all common art/sprite/audio/cache cleanup above. Only use
     * this for the ordinary fixed-screen console configuration. */
    if(!st_main_arrival_frames && st_main_page==PAGE_MAP && st_main_map_local &&
       !SCX_REG && !SCY_REG && !(LCDC_REG&0x28u) && !(VBK_REG&1u)){
        st_draw_local_chart(&st_main_game,st_main_target,st_main_tracked_world);
        return;
    }
#endif
#ifdef ST_MARKET_TAB_UPDATE
    direct_market=!st_main_arrival_frames && st_main_page==PAGE_MARKET &&
        !SCX_REG && !SCY_REG && !(LCDC_REG&0x28u) && !(VBK_REG&1u);
#endif
#ifdef ST_ACHIEVEMENT_REVIEW
    if(st_main_page==PAGE_FRONTIER || st_main_page==PAGE_CHARTERS || st_main_page==PAGE_NEW_GAME ||
       (st_main_page==PAGE_ENDING && st_main_game.frontier.charter && !st_main_final_frames)){
        st_front_draw();return;
    }
#endif
    /* The two panoramas replace every map and attribute cell in the
     * upper eight rows. Keep the old clear for framed charter artwork. */
    if(!st_main_arrival_frames && st_main_page==PAGE_ENDING &&
       st_main_game.game_over!=ST_CAREER_CHARTERED){
        if(st_main_final_frames){
            uint8_t retired=st_main_game.game_over==ST_CAREER_RETIRED;
            if(retired)st_homecoming(1u);else st_fallout(1u);
            st_cinematic_detail(retired?ST_DETAIL_HARBOR:ST_DETAIL_DEBRIS);
        }else{
            fill_bkg_rect_attributes(0u,8u,20u,10u,0u);
            VBK_REG=VBK_TILES;
            fill_bkg_rect(0u,8u,20u,10u,0u);
            st_draw_career_ending(&st_main_game);
        }
        return;
    }
    st_ui_colors_clear(direct_market && !st_main_market_profit);
#ifdef ST_ACHIEVEMENT_REVIEW
    if(!st_main_arrival_frames && (st_main_page==PAGE_QUICK || st_main_page==PAGE_SWAP || st_main_page==PAGE_SELL_ALL)){
        st_loop_draw();return;
    }
    if(!st_main_arrival_frames && st_main_page==PAGE_POD){
        st_draw_pod();return;
    }
#endif
    /* A failed terminal checkpoint owns a neutral decision screen. Never
     * draw a victory panorama, personal-best divider or ordinary result
     * controls until the same pending ending is successfully committed. */
    if(pending_result){
        st_ui_clear_screen();
        st_draw_unsaved_result(st_main_page==PAGE_RESULT_DISCARD,
            st_main_saved_game_status!=ST_SAVE_EMPTY);
        return;
    }
#if defined(ST_MARKET_TERMINAL_PREVIEW) && !defined(ST_UI_CLEAR_REFERENCE)
    /* Terminal publishes every visible cell itself: avoid generic
     * header/blank rows. All common art, audio, cache and attribute
     * cleanup above still runs. Only reuse patterns when the prior
     * full draw was this exact terminal, never after another page. */
    if(!st_main_arrival_frames && st_main_page==PAGE_MARKET &&
       !SCX_REG && !SCY_REG && !(LCDC_REG&0x28u) && !(VBK_REG&1u)){
        if(st_main_market_profit)st_draw_market_profit(&st_main_game,st_main_good,terminal_resident);
        else st_draw_market_terminal(&st_main_game,st_main_good,st_main_tab_sell,terminal_resident);
        market_terminal_resident=1u;
        return;
    }
#endif
    /* Finance owns its palette and complete heading, including the blank
     * second row. Do not print a generic title/world and immediately
     * replace it, or install a palette that finance immediately replaces.
     * Keep the common art/attribute cleanup and full console clear. */
    if(!st_main_arrival_frames && (st_main_page==PAGE_BANK || st_main_page==PAGE_BANK_AMOUNT || st_main_page==PAGE_COVERAGE)){
        st_ui_clear_screen();
        if(st_main_page==PAGE_BANK){
            st_draw_bank(&st_main_game,st_main_bank_feedback);
            st_cinematic_detail(ST_DETAIL_TELLER);
        }
        else if(st_main_page==PAGE_BANK_AMOUNT)st_draw_bank_amount(&st_main_game,&st_main_bank_edit);
        else st_draw_coverage(&st_main_game,st_main_coverage_feedback);
        return;
    }
#if defined(ST_MARKET_DIRECT_PREVIEW) && defined(ST_MARKET_PACKET_FAST) && !defined(ST_UI_CLEAR_REFERENCE)
    /* Prices, instructions and controls replace every tile except the
     * location row. The dialog leaves partial text only on the title,
     * name, action/warning, policy and optional basis rows. */
    if(direct_market){
        if(st_main_market_profit){
            st_draw_market_profit(&st_main_game,st_main_good,0u);
            return;
        }
        fill_bkg_rect(0u,1u,20u,1u,0u);
    }else if(!st_main_arrival_frames && st_main_page==PAGE_TRADE &&
       !SCX_REG && !SCY_REG && !(LCDC_REG&0x28u) && !(VBK_REG&1u)){
        /* Retire the old Back action before painting the new form.
         * The new keycaps appear only after the total is complete. */
        fill_bkg_rect(0u,17u,20u,1u,0u);
        fill_bkg_rect(0u,0u,20u,2u,0u);
        fill_bkg_rect(0u,3u,20u,2u,0u);
        fill_bkg_rect(0u,9u,20u,1u,0u);
        fill_bkg_rect(0u,12u,20u,1u,0u);
    }else
#endif
    {
        apply_palette();
        if(st_main_page==PAGE_TITLE)cls();
        else st_ui_clear_screen();
    }
    if(st_main_arrival_frames){
        gotoxy(1,14);printf("ARRIVING AT");
        gotoxy(1,15);printf("%s",st_system_names[st_main_game.current]);
        gotoxy(1,17);printf("A/B: SKIP");
        st_cinematic_arrival(&st_main_game);
        return;
    }
    if(st_main_page==PAGE_TITLE){
#ifdef ST_TITLE_ART_PREVIEW
        if(!st_main_title_menu){
            st_cinematic_title_prompt(st_main_resume_failed?3u:st_main_saved_game_status==ST_SAVE_RESULT?2u:st_main_saved_game_status?1u:0u);
        }else{
            st_draw_title_menu(st_main_saved_game_status,st_main_resume_failed,st_sram_selected_slot()+1u,st_audio_enabled());
        }
#else
        gotoxy(1,12);printf("START: NEW GAME");
        if(st_main_saved_game_status){
            gotoxy(1,13);printf("%s",st_main_resume_failed?"SAVE UNREADABLE":st_main_saved_game_status==ST_SAVE_RESULT ? "A: LAST RESULT" : "A: CONTINUE");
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
        if(st_main_saved_game_status)st_ui_emphasis_load();
#endif
        return;
    }
    if(st_main_page==PAGE_FLIGHT_HELP){st_draw_flight_help(&st_main_game);return;}
    if(st_main_page==PAGE_SETUP){
        st_draw_setup(st_main_setup_skills,st_main_setup_difficulty,st_main_setup_selection,st_main_setup_points_remaining(),st_main_setup_name);
#ifndef ST_ACHIEVEMENT_REVIEW
        /* Only the illustrated editor has a visor for the glint. */
        st_cinematic_detail(ST_DETAIL_PILOT);
#endif
        return;
    }
    if(st_main_page==PAGE_NAME){st_draw_name_editor();return;}
    if(st_main_page==PAGE_SLOT_SELECT){st_draw_save_slots(st_main_slot_cursor);return;}
    if(st_main_page==PAGE_RANKINGS){st_sram_load_all_scores(&st_main_scores);st_draw_rankings(&st_main_scores);return;}
#ifdef ST_ACHIEVEMENT_REVIEW
    if(st_main_page==PAGE_NG_RANKINGS){st_ach_draw_ng_rankings();return;}
    if(st_main_page==PAGE_CHALLENGE_CONFIRM || st_main_page==PAGE_LEVEL_GUIDE){st_draw_challenge_brief();return;}
    if(st_main_page==PAGE_BONUS_CONFIRM){st_draw_unused_points();return;}
#endif
    if(st_main_page==PAGE_RESTART){
        st_draw_replacement(st_sram_selected_slot()+1u);
#ifdef ST_ACHIEVEMENT_REVIEW
        st_front_summary();
#endif
        return;
    }
    if(st_main_page==PAGE_SHIP_LIST || st_main_page==PAGE_SHIP_CONFIRM){
        st_draw_ship_offer(&st_main_game,st_main_chosen_ship,
            st_main_page==PAGE_SHIP_CONFIRM?ST_OFFER_CONFIRM:st_main_ship_details,st_main_ship_keep,ST_SHOWCASE_ENTER);
        st_cinematic_detail(ST_DETAIL_SHOWROOM);
        return;
    }
    if(st_main_page==PAGE_LIFETIME){st_draw_lifetime(&st_main_game);return;}
    if(st_main_page!=PAGE_SHIP)header();
    if(st_main_page==PAGE_SERVICE_TIP){st_draw_service_tip(&st_main_game,st_main_tip_yes);return;}
    if(st_main_page==PAGE_SERVICE){st_draw_service(&st_main_game,st_main_service_choice,st_main_service_done);return;}
    if(st_main_page==PAGE_PORT_REPORT){
        st_draw_port_report(&st_main_game);
#ifdef ST_ACHIEVEMENT_REVIEW
        if(st_main_game.frontier.charter)st_front_hint();
#endif
        return;
    }
    if(st_main_page==PAGE_FLIGHT_OPTIONS){st_draw_flight_options(&st_main_game,st_main_flight_option);return;}
    if(st_main_page==PAGE_SPECIAL){st_draw_campaign_event(&st_main_game,st_main_campaign_feedback);return;}
    if(st_main_page==PAGE_QUEST_LOG){st_main_quest_count=st_draw_campaign_log(&st_main_game,st_main_quest_cursor,&st_main_quest_id);return;}
    if(st_main_page==PAGE_TRACK){st_draw_tracking(&st_main_game,st_main_track_cursor,st_main_tracked_world);return;}
    if(st_main_page==PAGE_NEWS){
        st_draw_news(&st_main_game,st_main_news_index,st_main_news_feedback);
#ifdef ST_ACHIEVEMENT_REVIEW
        if(st_ach_live_legacy_available(&st_main_game,1u)){
            uint8_t phase=st_ach_live_legacy_result();
            gotoxy(0u,16u);
            printf("%s",phase==ST_LEGACY_DONE?"SEL: JOB COMPLETE":
                        phase==ST_LEGACY_EXPIRED?"SEL: JOB EXPIRED":"SEL: LEGACY STORY");
        }
#endif
        return;
    }
#ifdef ST_ACHIEVEMENT_REVIEW
    if(st_main_page==PAGE_LEGACY){st_ach_draw_legacy(&st_main_game);return;}
#endif
    if(st_main_page==PAGE_ROSTER){
        st_draw_mercenary_roster(&st_main_game,st_main_roster_selected,st_main_roster_confirm,st_main_roster_feedback,0u);
        roster_resident=1u;
        return;
    }
    if(st_main_page==PAGE_ENCOUNTER){
        st_draw_encounter(&st_main_game,st_main_enc_feedback,&st_main_enc_choice,&st_main_enc_good,&st_main_drawn_encounter_round,st_main_enc_confirm,st_main_enc_last_action,st_main_enc_auto);
        if(st_main_enc_auto){st_draw_auto_controls(&st_main_game,st_main_enc_auto);st_auto_begin(&st_main_game);}
        return;
    }
#ifdef ST_MOON_FINALE_PREVIEW
    if(st_main_page==PAGE_MOON_FINALE){st_moon_finale_begin();return;}
#endif
    if(st_main_page==PAGE_ENDING){st_draw_career_ending(&st_main_game);return;}
    if(st_main_page==PAGE_CAREER || st_main_page==PAGE_RETIRE){
        st_draw_career(&st_main_game,st_main_page==PAGE_RETIRE);
        st_cinematic_detail(ST_DETAIL_CREST);
        return;
    }
    if(st_main_page==PAGE_STATS){
        st_draw_commander_stats(&st_main_game);
        st_cinematic_detail(ST_DETAIL_CREST);
        return;
    }
    if(st_main_page==PAGE_HUB){
        st_draw_hub(&st_main_game,st_main_menu_item,st_main_enc_feedback,0u);
    }else if(st_main_page==PAGE_MARKET){
        if(st_main_market_profit){st_draw_market_profit(&st_main_game,st_main_good,0u);return;}
#ifdef ST_MARKET_TERMINAL_PREVIEW
        st_draw_market_terminal(&st_main_game,st_main_good,st_main_tab_sell,0u);return;
#endif
#ifndef ST_MARKET_PACKET_FAST
        gotoxy(0,2);printf("%s  Cr:",st_main_tab_sell?"SELL":"BUY");print_credits(st_main_game.credits);
#endif
        st_draw_market_prices(&st_main_game,st_main_good,st_main_tab_sell);
#ifndef ST_MARKET_PACKET_FAST
        gotoxy(0,15);printf("%s",st_main_tab_sell ? "SEL:Dump Hold:Profit" : ST_MARKET_BUY_HINT);
#endif
#ifdef ST_UI_FONT_PREVIEW
#ifndef ST_HUB_RESIDENT_REFERENCE
        if(!(st_main_terminal_report_roundtrip&ST_HUB_RETAIN_EMPHASIS))
#endif
            st_ui_emphasis_load();
        st_ui_emphasize_text(0u,0u,"MARKET"); /* not hold figures */
        st_ui_emphasize_text(0u,1u,st_system_names[st_main_game.current]);
#endif
    }else if(st_main_page==PAGE_TRADE){
        st_draw_trade_dialog(&st_main_game,st_main_dumping>=2u?st_main_enc_good:st_main_good,st_main_dumping,st_main_tab_sell,st_main_quantity,st_main_max_trade_quantity(),st_main_trade_price());
    }else if(st_main_page==PAGE_MAP){
        if(st_main_map_local)st_draw_local_chart(&st_main_game,st_main_target,st_main_tracked_world);
        else st_draw_galaxy_map_mode(&st_main_game,st_main_target,st_main_jump_mode,st_main_tracked_world);
    }else if(st_main_page==PAGE_WARP){
        st_draw_warp_confirm(&st_main_game,st_main_target,st_main_jump_mode,st_main_warp_error);
    }else if(st_main_page==PAGE_AVERAGE){
        st_draw_average_prices(&st_main_game,st_main_target,st_main_average_difference);
    }else if(st_main_page==PAGE_SHIP){
        uint8_t item_total=st_main_ship_item_count();
        if(st_main_ship_menu>=item_total)st_main_ship_menu=0u;
        st_draw_shipyard_menu(&st_main_game,st_main_ship_menu,st_main_ship_feedback,item_total,yard_resident);
        st_cinematic_detail(ST_DETAIL_BAY);
        yard_resident=ST_YARD_RETAIN_LOW|ST_YARD_RETAIN_HIGH;
    }else if(st_main_page==PAGE_EQUIPMENT_OVERVIEW){
        st_draw_installed_gear(&st_main_game);
    }else if(st_main_page==PAGE_CREW){
        st_draw_crew_contracts(&st_main_game,st_main_crew_role,st_main_ship_feedback);
    }else if(st_main_page==PAGE_GEAR_LIST || st_main_page==PAGE_GEAR_CONFIRM){
        st_draw_equipment_buy(&st_main_game,st_main_gear_category,st_main_gear_item,st_main_page==PAGE_GEAR_CONFIRM,st_main_ship_feedback,0u);
    }else if(st_main_page==PAGE_GEAR_SELL || st_main_page==PAGE_GEAR_SELL_CONFIRM){
        st_draw_equipment_sell(&st_main_game,st_main_sell_category,st_main_gear_slot,st_main_page==PAGE_GEAR_SELL_CONFIRM,st_main_ship_feedback,0u);
    }
}
