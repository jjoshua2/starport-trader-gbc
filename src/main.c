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
#include "profile_carry.h"
#include "game.h"
#include "recovery.h"
#include "career.h"
#include "career_ui.h"
#include "crew.h"
#include "main_game.h"
#include "audio.h"
#include "cinematic.h"
#include "menu_motion.h"
#include "approach.h"
#include "hangar.h"
#include "hub_landscape.h"
#include "dock_hull.h"
#include "shipyard_ui.h"
#include "sram_gb.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "frontier_ui.h"
#include "achievement_live.h"
#define st_sram_load(g) st_ach_live_load(g)
#endif
#include "galaxy_render.h"
#include "local_chart.h"
#include "local_chart_cache.h"
#include "local_chart_prepare.h"
#include "trade_render.h"
#include "market_profit_ui.h"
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
#include "pilot_ui.h"
#include "pod_ui.h"
#define st_game_purchase_ship_selected st_ach_live_ship
#define st_game_buy_equipment st_ach_live_equip
#define st_game_dump st_ach_live_dump
#define st_recovery_buy_pod st_ach_live_pod
#define st_news_buy st_ach_live_news
#define st_game_repay st_ach_live_repay
#define st_career_finish st_ach_live_finish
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

#include "main_screen.h"
STGame st_main_game;
STHighScores st_main_scores;
uint8_t st_main_page=PAGE_TITLE;
uint8_t st_main_menu_item=0;
uint8_t st_main_good=0;
uint8_t st_main_target=0;
uint8_t st_main_tab_sell=0;
uint8_t st_main_market_profit;
static uint8_t market_select_held;
uint8_t st_main_quantity=1;
#ifdef ST_TITLE_ART_PREVIEW
uint8_t st_main_title_menu; /* secondary menu only; never saved */
#endif
static STUIInput ui_input;
static uint8_t port_start_held; /* transient, never saved */
uint8_t st_main_jump_mode;
uint8_t st_main_average_difference;
uint8_t st_main_map_local;
uint8_t st_main_track_cursor;
uint8_t st_main_tracked_world=ST_SYSTEMS;
uint8_t st_main_dumping; /* 0 market, 1 dump, 2 jettison, 3 plunder, 4 orbit buy, 5 orbit sell */
static uint32_t ticks=1UL;
uint8_t st_main_setup_difficulty=2u;
uint8_t st_main_setup_selection=0u;
uint8_t st_main_setup_skills[4]={5u,5u,5u,5u};
char st_main_setup_name[ST_SCORE_MAX_NAME+1u];
#ifdef ST_ACHIEVEMENT_REVIEW
uint8_t st_main_setup_budget=20u,st_main_setup_max_difficulty=3u;
uint8_t st_main_setup_choices=1u,st_main_setup_choice,st_main_setup_scenario;
uint8_t st_main_guide_level;
static uint32_t setup_scenario_seed;
static uint8_t setup_scenario_seed_valid;
#endif
uint8_t st_main_setup_points_remaining(void) ST_MAIN_BANKED {
    uint8_t i,sum=0;
    for(i=0;i<4;i++)sum=(uint8_t)(sum+st_main_setup_skills[i]);
#ifdef ST_ACHIEVEMENT_REVIEW
    return sum<=st_main_setup_budget?(uint8_t)(st_main_setup_budget-sum):0u;
#else
    return (uint8_t)(20u-sum);
#endif
}
uint8_t st_main_saved_game_status=ST_SAVE_EMPTY;
/* Dirty-only port autosave: approximately five seconds of idle VBlanks. */
#define ST_PORT_SAVE_IDLE_FRAMES 300u
static uint16_t pending_save;
uint8_t st_main_resume_failed;
uint8_t st_main_slot_cursor;
uint8_t st_main_restart_origin;
uint8_t st_main_arrival_frames,st_main_final_frames;
/* Explicit VRAM ownership, not a saved/cache identity. The same landed
 * visit may retain hub bank-1 scenery/hull and bank-0 medium glyphs
 * across an audited allowlist of text-only/bank-0 pages. All other pages
 * and actual travel invalidate it. Title resume retains glyphs only. */
uint8_t st_main_terminal_report_roundtrip;
uint16_t st_main_drawn_encounter_round;
uint8_t st_main_enc_feedback=ST_ENC_OUTCOME_ADVANCED;
uint8_t st_main_enc_choice=0u;
uint8_t st_main_enc_good=0u;
uint8_t st_main_enc_confirm=0u;
/* Only active in the current contact, never serialized. */
uint8_t st_main_enc_auto;
uint8_t st_main_enc_last_action;
static uint8_t enc_one;
static uint8_t help_return;
uint8_t st_main_bank_feedback=0u;
uint8_t st_main_warp_error=ST_TRADE_OK;
STBankAmount st_main_bank_edit;
uint8_t st_main_coverage_feedback=ST_TRADE_NONE;
uint8_t st_main_ship_menu=0;
uint8_t st_main_chosen_ship=2;
uint8_t st_main_gear_category=0;
uint8_t st_main_gear_item=0;
uint8_t st_main_gear_slot=0;
uint8_t st_main_gear_manage_return;
uint8_t st_main_ship_feedback=255;
uint8_t st_main_ship_keep;
static uint8_t gear_return;
uint8_t st_main_ship_details;
uint8_t st_main_service_choice;
static uint8_t service_return;
uint8_t st_main_service_done;
static uint8_t tip_return;
uint8_t st_main_tip_yes;
uint8_t st_main_sell_category;
uint8_t st_main_crew_role;
uint8_t st_main_campaign_feedback=255u;
uint8_t st_main_quest_return;
#ifdef ST_ACHIEVEMENT_REVIEW
uint8_t st_main_legacy_return;
#endif
uint8_t st_main_quest_cursor;
uint8_t st_main_quest_count;
uint8_t st_main_quest_id;
uint8_t st_main_quest_map_return;
uint8_t st_main_news_index;
uint8_t st_main_news_feedback;
uint8_t st_main_flight_option;
uint8_t st_main_roster_selected;
uint8_t st_main_roster_confirm;
uint8_t st_main_roster_feedback;
static const uint8_t menu_pages[]={PAGE_MARKET,PAGE_MAP,PAGE_SHIP,PAGE_SERVICE,PAGE_BANK,PAGE_CAREER};

#define HUB_ITEMS ((uint8_t)(sizeof(menu_pages)/sizeof(menu_pages[0])))
#define SHIP_ITEMS ST_SHIPYARD_ACTION_COUNT
uint8_t st_main_ship_item_count(void) ST_MAIN_BANKED {
    return st_main_game.services.crew_roles ? SHIP_ITEMS : SHIP_ITEMS-1u;
}
static uint8_t item_count(void){
    if(st_main_gear_category==ST_EQUIP_WEAPON)return ST_BUYABLE_WEAPONS;
    if(st_main_gear_category==ST_EQUIP_SHIELD)return ST_BUYABLE_SHIELDS;
    return ST_GADGET_OFFERS(&st_main_game);
}


#ifdef ST_ACHIEVEMENT_REVIEW
uint8_t st_main_max_trade_quantity(void) ST_MAIN_BANKED {
    return st_ach_review_quantity(&st_main_game,st_main_good,st_main_enc_good,st_main_dumping,st_main_tab_sell);
}
uint16_t st_main_trade_price(void) ST_MAIN_BANKED {
    return st_ach_review_price(&st_main_game,st_main_good,st_main_enc_good,st_main_dumping,st_main_tab_sell);
}
#define route_target(from,to) st_ach_review_route(&st_main_game,st_main_jump_mode,to)
#define choose_target(direction) (st_main_target=st_ach_review_target(&st_main_game,st_main_jump_mode,st_main_target,direction))
#else
uint8_t st_main_max_trade_quantity(void) ST_MAIN_BANKED {
    uint16_t n;
    if(!st_main_dumping)return st_trade_screen_max_quantity(&st_main_game,st_main_good,st_main_tab_sell);
    n=st_main_dumping==1u ? st_game_dump_limit(&st_main_game,st_main_good) : st_main_dumping==3u ? st_game_encounter_plunder_limit(&st_main_game,st_main_enc_good) :
        st_main_dumping>=4u ? st_game_encounter_trade_limit(&st_main_game,st_main_dumping==4u?ST_ENC_ACTION_BUY:ST_ENC_ACTION_SELL,st_main_enc_good) : st_main_game.cargo[st_main_enc_good];
    return (uint8_t)(n>75u?75u:n);
}
uint16_t st_main_trade_price(void) ST_MAIN_BANKED {
    uint8_t selected=st_main_dumping>=2u?st_main_enc_good:st_main_good;
    return st_main_dumping==1u ? 5u*(st_main_game.difficulty+1u) :
           st_main_dumping>=4u ? st_game_encounter_quote(&st_main_game,st_main_dumping==4u?ST_ENC_ACTION_BUY:ST_ENC_ACTION_SELL,selected) :
           st_main_dumping>=2u ? 0u : st_main_tab_sell?st_main_game.sell_price[selected]:st_main_game.buy_price[selected];
}
static uint8_t route_target(uint8_t from,uint8_t to){
    (void)from;
    return st_main_jump_mode ? to<ST_SYSTEMS && to!=st_main_game.current : st_map_is_reachable(&st_main_game,to);
}
static void choose_target(uint8_t direction){
    uint8_t n=0,idx=st_main_target;
#ifndef ST_MAP_NAV_REFERENCE
    if(!st_main_jump_mode){
        st_main_target=st_map_next_target(&st_main_game,st_main_target,direction);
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
        if(route_target(st_main_game.current,idx)){st_main_target=idx;return;}
    }
}
#endif
#if defined(ST_LOCAL_CACHE_ENABLED) && defined(ST_LOCAL_PRECACHE_PREVIEW)
/* The chart belongs to the landed planet, not the currently open menu.
 * Recheck its exact context only after operations that can change it. */
#define ST_PRECACHE_VALIDATE() st_local_precache_validate(&st_main_game,st_main_tracked_world)
#else
#define ST_PRECACHE_VALIDATE() ((void)0)
#endif
static void draw(void){st_main_draw();}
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
static uint8_t save_active(void){
    pending_save=0u;
    if(!st_checkpoint(0u))return 0u;
    st_main_saved_game_status=ST_SAVE_ACTIVE;
    return 1u;
}
static uint8_t manual_save(void){
    if(!save_active())return 0u;
    st_audio_play(ST_AUDIO_SAVE);
    return 1u;
}
static void save_result(uint8_t cue){
    pending_save=0u;
    st_result_checkpoint(cue);
}
static void mark_dirty(void){
    pending_save=ST_PORT_SAVE_IDLE_FRAMES;
}
static void idle_autosave(uint8_t keys){
    if(!pending_save)return;
    /* Do not save while a key is held or the voyage is unresolved.
     * Read-only port screens are safe: proposed menu values aren't game state. */
    if(keys || st_main_arrival_frames || st_main_game.encounter.active || st_main_game.encounter.arrival_pending ||
       st_main_game.game_over || st_main_page==PAGE_TITLE || st_main_page==PAGE_SLOT_SELECT){
        pending_save=ST_PORT_SAVE_IDLE_FRAMES;
        return;
    }
    if(--pending_save==0u)save_active();
}
static void maybe_service_tip(void){
    if(st_service_tip_pending(&st_main_game)){
        tip_return=st_main_page;st_main_tip_yes=1u;st_main_page=PAGE_SERVICE_TIP;
    }
}
static void start_new(void){
    STProfileCarry profile;
#ifdef ST_ACHIEVEMENT_REVIEW
    uint8_t choice=st_main_setup_choice;
    st_refresh_setup_limits();
    if(!st_setup_valid() || choice!=st_main_setup_choice){st_main_page=PAGE_SETUP;draw();return;}
#endif
    pending_save=0u;
#ifndef ST_HUB_RESIDENT_REFERENCE
    st_main_terminal_report_roundtrip=0u;
#endif
#ifdef ST_MAP_VISIT_CACHE
    st_map_visit_reset();
#endif
#ifdef ST_TITLE_ART_PREVIEW
    st_main_title_menu=0u;
#endif
    st_cinematic_clear();
    cls();
    loading_speed(1u);
    st_genesis();
    st_profile_capture(&profile);
    st_name_picker_prepare(st_main_setup_name,ticks,st_main_saved_game_status);
#ifdef ST_ACHIEVEMENT_REVIEW
    if(st_ach_live_create_mode(&st_main_game,choice?setup_scenario_seed:ticks ^ 0xBEEF1234UL,
            st_ach_setup_level(choice,st_main_setup_difficulty),st_main_setup_skills,st_main_setup_name,
            st_ach_setup_mode(choice),choice?st_main_setup_scenario:0u)){
#else
    if(st_game_new_commander(&st_main_game,ticks ^ 0xBEEF1234UL,st_main_setup_difficulty,
          st_main_setup_skills[0],st_main_setup_skills[1],st_main_setup_skills[2],st_main_setup_skills[3])){
#endif
        st_profile_apply(&profile);st_main_resume_failed=0u;
#ifndef ST_ACHIEVEMENT_REVIEW
        (void)st_career_copy_name(st_main_game.commander_name,st_main_setup_name);
#endif
        st_main_setup_name[0]=0;
#ifdef ST_ACHIEVEMENT_REVIEW
        setup_scenario_seed_valid=0u;
#endif
        st_main_good=0;st_main_menu_item=0;st_main_tab_sell=0;st_main_ship_menu=0;st_main_ship_feedback=255;
        st_main_gear_category=st_main_gear_item=st_main_sell_category=st_main_gear_slot=0u;
        st_main_enc_auto=0u;
        st_main_enc_confirm=0u;st_main_enc_choice=0u;st_main_enc_good=0u;st_main_enc_feedback=ST_ENC_OUTCOME_ADVANCED;
        st_main_jump_mode=st_main_map_local=0u;st_main_tracked_world=ST_SYSTEMS;st_main_target=st_main_game.current;
        /* Publish an active record between captains before any gameplay
         * or ending can use the previous career's result checkpoint. */
#ifdef ST_ACHIEVEMENT_REVIEW
        if(st_front_launch() && st_initial_checkpoint()){
#else
        if(st_initial_checkpoint()){
#endif
            st_main_page=PAGE_HUB;
#ifdef ST_ACHIEVEMENT_REVIEW
            st_setup_next_captain();
            if(st_main_game.frontier.charter)st_front_resume();else
#endif
            maybe_service_tip();
        }else st_main_page=PAGE_TITLE;
    }else{
        st_main_page=PAGE_TITLE;
    }
    /* New-career initialization includes its first durable save. Always
     * restore normal speed before returning to interactive gameplay. */
    loading_speed(0u);
    draw();
    if(st_main_page==PAGE_HUB)st_hub_launch_hint();
}
/* Do not touch the old career until the allocation and, if applicable,
 * replacement confirmations have both been accepted. */
static void request_new_confirmed(void){
    if(!st_main_saved_game_status){start_new();return;}
    st_main_restart_origin=st_main_page;
    st_main_page=PAGE_RESTART;
    draw();
}
#ifdef ST_ACHIEVEMENT_REVIEW
static void request_new_reviewed(void){
    if(st_main_setup_points_remaining()){
        st_main_page=PAGE_BONUS_CONFIRM;draw();return;
    }
    request_new_confirmed();
}
#endif
static void request_new(void){
#ifdef ST_ACHIEVEMENT_REVIEW
    uint8_t choice=st_main_setup_choice;
    if(st_main_page!=PAGE_SETUP){st_begin_commander();draw();return;}
    st_refresh_setup_limits();
    if(!st_setup_valid() || choice!=st_main_setup_choice){st_main_page=PAGE_SETUP;draw();return;}
    if(choice){
        /* Freeze the seed across both subsequent confirmations. A cancelled
         * brief never enters the constructor or publishes a discovery. */
        if(!setup_scenario_seed_valid){setup_scenario_seed=ticks ^ 0xBEEF1234UL;setup_scenario_seed_valid=1u;}
        if(!st_ach_live_setup_preview(choice,setup_scenario_seed,&st_main_setup_scenario)){
            st_main_page=PAGE_SETUP;draw();return;
        }
        st_main_page=PAGE_CHALLENGE_CONFIRM;draw();return;
    }
    request_new_reviewed();
#else
    if(st_main_setup_points_remaining()){
        st_audio_play(ST_AUDIO_DENIED);
        st_main_page=PAGE_SETUP;
        draw();return;
    }
    request_new_confirmed();
#endif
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
/* A route may finish with a reactor meltdown even if the last encounter
 * action returned ADVANCED, TRADED, or another ordinary result. Only
 * consult this notice at the actual arrival/reveal boundary. */
static uint8_t arrival_cue(uint8_t fallback){
    if(!st_main_game.encounter.active &&
       st_main_game.cargo_quests.notice==ST_CARGO_NOTICE_MELTDOWN)
        return st_main_game.game_over?ST_AUDIO_LOSS:ST_AUDIO_RESCUE;
    return fallback;
}
static void encounter_result_audio(uint8_t act){
    uint8_t cue=arrival_cue(ST_AUDIO_CUE_COUNT);
    if(cue!=ST_AUDIO_CUE_COUNT)st_audio_play(cue);
    else if(st_main_enc_feedback==ST_ENC_OUTCOME_ADVANCED && act==ST_ENC_ACTION_IGNORE)
        st_audio_play(st_main_game.encounter.active?ST_AUDIO_CONTACT:ST_AUDIO_LAND);
    else st_audio_encounter(st_main_enc_feedback,act);
}
#ifndef ST_ACHIEVEMENT_REVIEW
#define st_arrival_page() (st_main_game.encounter.active?PAGE_ENCOUNTER:PAGE_HUB)
#endif
static void accept_encounter_action(uint8_t act){
    if(st_main_enc_feedback!=ST_ENC_OUTCOME_INVALID){
        st_main_enc_choice=st_main_enc_feedback==ST_ENC_OUTCOME_STILL_FIGHTING?st_game_encounter_round_focus(&st_main_game,act):0u;
        st_main_enc_last_action=act;
    }
    if(st_main_enc_feedback!=ST_ENC_OUTCOME_INVALID){
        if(st_main_game.game_over){
            (void)st_career_finish(&st_main_game,&st_main_scores,ST_CAREER_DEFEAT);
            save_result(ST_AUDIO_LOSS);
        }else{
            if(!st_main_game.encounter.active)save_active();
            st_main_page=st_arrival_page();
        }
    }
    /* The result helper publishes defeat only after a successful write.
     * Rescue and ordinary arrival cues still follow their checkpoint. */
    /* A continuing round has one composite action/impact cue below. */
    if(!st_main_game.game_over && st_main_enc_feedback!=ST_ENC_OUTCOME_STILL_FIGHTING)encounter_result_audio(act);
    st_main_enc_auto=0u;
    if(st_main_enc_feedback==ST_ENC_OUTCOME_STILL_FIGHTING && st_main_page==PAGE_ENCOUNTER &&
       st_auto_after_round(&st_main_game,act,enc_one)){
        st_main_enc_auto=act;
    }
}
static void resolve_encounter_action(uint8_t act){
    st_auto_note_before(&st_main_game);
    st_main_enc_feedback=st_ui_encounter_action(&st_main_game,act);
    accept_encounter_action(act);
}
/* Both port map shortcuts preserve the current hub selection and
 * revalidate the remembered normal destination against current fuel. */
static void enter_port_map(uint8_t local){
    st_main_quest_map_return=0u;
    st_main_page=PAGE_MAP;st_main_jump_mode=0u;st_main_map_local=local;st_map_view_reset();
    if(!route_target(st_main_game.current,st_main_target)){st_main_target=st_main_game.current;choose_target(1);}
}
static void press_trade_and_travel(uint8_t key);
#ifdef ST_ACHIEVEMENT_REVIEW
/* Keep the expanded setup and flight handlers within SDCC's optimizer budget. */
static void press_flight(uint8_t key);
#endif
static void press(uint8_t key){
    if(st_result_key(key))return;
#ifdef ST_ACHIEVEMENT_REVIEW
    {
        uint8_t event=st_front_key(key);
        if(event){
            if(event==FD_SAVE)save_active();
            if(event==FD_FINISH && st_career_finish(&st_main_game,&st_main_scores,ST_CAREER_RETIRED))
                save_result(ST_AUDIO_RETIRE);
            draw();return;
        }
    }
    if(st_main_page==PAGE_NG_RANKINGS){
        if(key&J_B){st_audio_play(ST_AUDIO_CANCEL);st_main_page=PAGE_RANKINGS;draw();}
        return;
    }
    if(st_main_page==PAGE_RANKINGS && key==J_RIGHT){
        st_audio_play(ST_AUDIO_MOVE);st_main_page=PAGE_NG_RANKINGS;draw();return;
    }
    if((st_main_page==PAGE_RANKINGS && key==J_SELECT) || (st_main_page==PAGE_CAREER && key==J_LEFT)){
        st_ach_live_browse(st_main_page==PAGE_CAREER?&st_main_game:0);
        ui_input.last_keys=joypad();st_ui_disarm(&ui_input);draw();return;
    }
#endif
#ifdef ST_ACHIEVEMENT_REVIEW
    if(st_main_page==PAGE_SLOT_SELECT && key==J_A){
        if(st_select_captain()){pending_save=0u;setup_scenario_seed_valid=0u;}
        st_main_page=PAGE_TITLE;
        /* From the splash, fall through to the normal resume / new-game
         * path. The secondary menu still allows selection without loading. */
#ifdef ST_TITLE_ART_PREVIEW
        if(st_main_title_menu || st_main_resume_failed)
#endif
        {st_audio_play(ST_AUDIO_CONFIRM);draw();return;}
    }
#endif
#ifdef ST_TITLE_ART_PREVIEW
    if(st_main_page==PAGE_TITLE){
        if(!st_main_title_menu){
#ifdef ST_ACHIEVEMENT_REVIEW
            if(key==J_UP || key==J_DOWN){
                st_main_slot_cursor=st_sram_selected_slot();st_main_page=PAGE_SLOT_SELECT;
                st_audio_play(ST_AUDIO_MOVE);draw();return;
            }
#endif
            if(key&(J_A|J_START)){
                if(st_main_resume_failed){st_main_title_menu=1u;draw();return;}
                key=st_main_saved_game_status?J_A:J_START;
            }else if(key&J_SELECT){st_main_title_menu=1u;st_audio_play(ST_AUDIO_CONFIRM);draw();return;}
            else return;
        }else if(key&J_LEFT){st_main_title_menu=0u;st_audio_play(ST_AUDIO_CANCEL);draw();return;}
    }
#endif
    if(st_main_page==PAGE_TITLE && (key & J_B)){
        st_audio_toggle();
        st_save_cartridge_options();
        draw();return;
    }
    st_main_menu_audio(key);
    /* Pure cursor moves cannot change game state. Do not clear/redraw
     * static screens or checksum every bank just to move an arrow. */
    if(key==J_UP || key==J_DOWN){
        uint8_t old;
        if(st_main_page==PAGE_HUB){
            old=st_main_menu_item;
            st_main_menu_item=key==J_UP?(st_main_menu_item?st_main_menu_item-1u:HUB_ITEMS-1u):(uint8_t)((st_main_menu_item+1u)%HUB_ITEMS);
            st_move_hub_cursor(old,st_main_menu_item);
            return;
        }
        if(st_main_page==PAGE_MARKET){
            old=st_main_good;
            st_main_good=key==J_UP?(st_main_good?st_main_good-1u:ST_GOODS-1u):(uint8_t)((st_main_good+1u)%ST_GOODS);
            if(st_main_market_profit)st_move_market_profit(&st_main_game,old,st_main_good);
#ifdef ST_MARKET_TERMINAL_PREVIEW
            else st_move_market_terminal(&st_main_game,old,st_main_good,st_main_tab_sell);
#else
            else st_move_market_cursor(&st_main_game,old,st_main_good,st_main_tab_sell);
#endif
            return;
        }
        if(st_main_page==PAGE_SHIP_LIST){
            st_main_chosen_ship=key==J_UP?(st_main_chosen_ship?st_main_chosen_ship-1u:ST_BUYABLE_SHIPS-1u):
                (uint8_t)((st_main_chosen_ship+1u)%ST_BUYABLE_SHIPS);
            st_draw_ship_offer(&st_main_game,st_main_chosen_ship,st_main_ship_details,0u,ST_SHOWCASE_HULL);return;
        }
        if(st_main_page==PAGE_SHIP){
            old=st_main_ship_menu;
            st_main_ship_menu=key==J_UP?(st_main_ship_menu?st_main_ship_menu-1u:st_main_ship_item_count()-1u):
                (uint8_t)((st_main_ship_menu+1u)%st_main_ship_item_count());
            st_move_shipyard(old,st_main_ship_menu);
            if(st_main_ship_feedback!=255u){
                st_main_ship_feedback=255u;fill_bkg_rect(0,15,20,1,0u);
            }
            return;
        }
        if(st_main_page==PAGE_FLIGHT_OPTIONS){
            old=st_main_flight_option;
            st_main_flight_option=key==J_UP?(st_main_flight_option?st_main_flight_option-1u:ST_PREF_COUNT):
                (uint8_t)((st_main_flight_option+1u)%(ST_PREF_COUNT+1u));
            st_move_flight_option(&st_main_game,old,st_main_flight_option);
            return;
        }
        if(st_main_page==PAGE_SLOT_SELECT){
            old=st_main_slot_cursor;
            st_main_slot_cursor=key==J_UP?(st_main_slot_cursor?st_main_slot_cursor-1u:ST_SAVE_CAREERS-1u):(uint8_t)((st_main_slot_cursor+1u)%ST_SAVE_CAREERS);
            move_cursor((uint8_t)(3u+3u*old),(uint8_t)(3u+3u*st_main_slot_cursor));
            return;
        }
    }
    if(st_main_page==PAGE_TITLE){
        if(key & J_START)request_new();
        else if(key & J_SELECT){
#ifdef ST_ACHIEVEMENT_REVIEW
            if(st_choose_career()){draw();return;}
            st_refresh_setup_limits();
#endif
            st_main_page=PAGE_SETUP;draw();}
        else if(key & J_UP){st_main_slot_cursor=st_sram_selected_slot();st_main_page=PAGE_SLOT_SELECT;draw();}
        else if(key & J_DOWN){st_main_page=PAGE_RANKINGS;draw();}
        else if(key & J_RIGHT){help_return=PAGE_TITLE;st_flight_help_begin(0u);st_main_page=PAGE_FLIGHT_HELP;draw();}
        else if((key & J_A) && st_main_saved_game_status && !st_main_resume_failed){
            uint8_t restored;
#ifdef ST_MAP_VISIT_CACHE
            st_map_visit_reset();
#endif
            loading_speed(1u);
            restored=st_sram_load(&st_main_game);
            if(!restored){loading_speed(0u);st_main_resume_failed=1u;st_audio_play(ST_AUDIO_DENIED);draw();return;}
#ifdef ST_TITLE_ART_PREVIEW
            st_main_title_menu=0u;
#endif
            if(restored==ST_RESTORE_RECOVERED){
                /* Scores were loaded before semantic recovery. Refresh
                 * before a pending defeat can commit its final result. */
                st_sram_load_scores(&st_main_scores);
                st_main_saved_game_status=st_main_game.game_over ? ST_SAVE_RESULT : ST_SAVE_ACTIVE;
            }
            pending_save=0u;
            st_main_page=st_main_game.game_over ? PAGE_ENDING :
                (st_main_game.encounter.active ? PAGE_ENCOUNTER : PAGE_HUB);
            if(st_main_game.game_over==ST_CAREER_PENDING_DEFEAT &&
                st_career_finish(&st_main_game,&st_main_scores,ST_CAREER_DEFEAT)){
                save_result(ST_AUDIO_CUE_COUNT);
            }
            st_main_good=0;st_main_menu_item=0;st_main_tab_sell=0;st_main_ship_menu=0;st_main_ship_feedback=255;
            st_main_gear_category=st_main_gear_item=st_main_sell_category=st_main_gear_slot=0u;
            st_main_enc_choice=0u;st_main_enc_good=0u;st_main_enc_feedback=ST_ENC_OUTCOME_ADVANCED;
            st_main_jump_mode=st_main_map_local=0u;st_main_tracked_world=ST_SYSTEMS;
            if(!st_main_game.game_over)st_main_target=st_main_game.current;
#ifdef ST_ACHIEVEMENT_REVIEW
            if(st_main_page==PAGE_HUB && st_main_game.frontier.here)st_front_resume();
#endif
            if(st_main_page==PAGE_HUB)maybe_service_tip();
#ifdef ST_UI_FONT_PREVIEW
            if(st_main_page==PAGE_HUB)st_main_terminal_report_roundtrip=ST_HUB_RETAIN_EMPHASIS;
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
    if(st_main_page==PAGE_SLOT_SELECT){
        if(key & J_B){st_main_page=PAGE_TITLE;draw();return;}
        if(key & J_UP)st_main_slot_cursor=st_main_slot_cursor?st_main_slot_cursor-1u:ST_SAVE_CAREERS-1u;
        else if(key & J_DOWN)st_main_slot_cursor=(uint8_t)((st_main_slot_cursor+1u)%ST_SAVE_CAREERS);
#ifndef ST_ACHIEVEMENT_REVIEW
        else if(key & J_A){
            if(st_main_slot_cursor!=st_sram_selected_slot()){
                (void)st_sram_select_slot(st_main_slot_cursor);
                pending_save=0u;
                st_main_saved_game_status=st_sram_load_status_scores(&st_main_scores);st_main_resume_failed=0u;
                /* Do not inherit another player's unsaved commander setup. */
                st_main_setup_selection=0u;st_main_setup_difficulty=2u;
                memset(st_main_setup_skills,5,sizeof(st_main_setup_skills));
                st_main_setup_name[0]=0;
            }
            st_main_page=PAGE_TITLE;
        }
#endif
        draw();return;
    }
    if(st_main_page==PAGE_FLIGHT_HELP){
        uint8_t result=st_flight_help_key(&st_main_game,key);
        if(result==ST_FLIGHT_HELP_RENDERED)return;
        if(result==ST_FLIGHT_HELP_BACK)st_main_page=help_return;
        else if(result==ST_FLIGHT_HELP_CHANGED)mark_dirty();
        draw();return;
    }
    /* Back wins before either setup shortcut, including the level guide. */
    if(st_main_page==PAGE_SETUP && (key & J_B)){
        st_main_page=PAGE_TITLE;draw();return;
    }
#ifdef ST_ACHIEVEMENT_REVIEW
    /* Preview even locked levels without changing the actual allocation. */
    if(st_main_page==PAGE_SETUP && (key&J_SELECT) && st_main_setup_selection==4u){
        st_main_guide_level=st_ach_setup_level(st_main_setup_choice,st_main_setup_difficulty);
        st_main_page=PAGE_LEVEL_GUIDE;
        draw();return;
    }
    if(st_main_page==PAGE_LEVEL_GUIDE){
        if(key&J_B)st_main_page=PAGE_SETUP;
        else if(key==J_LEFT)st_main_guide_level=st_main_guide_level?st_main_guide_level-1u:4u;
        else if(key==J_A || key==J_RIGHT){
            if(++st_main_guide_level>=5u)st_main_guide_level=0u;
        }else return;
        draw();return;
    }
    if(st_main_page==PAGE_CHALLENGE_CONFIRM){
        if(key & J_B){st_main_page=PAGE_SETUP;draw();}
        else if(key==J_A){
            st_main_page=PAGE_SETUP;
            if(!st_setup_valid()){draw();return;}
            request_new_reviewed();
        }
        return;
    }
    if(st_main_page==PAGE_BONUS_CONFIRM){
        /* A fresh A edge is required; START/directions cannot confirm.
         * B always returns to editing, not to the destructive prompt. */
        if(key & J_B){st_main_page=PAGE_SETUP;draw();}
        else if(key==J_A){
            st_main_page=PAGE_SETUP;
            if(!st_setup_valid()){draw();return;}
            request_new_confirmed();
        }
        return;
    }
#endif
    if(st_main_page==PAGE_RESTART){
        if(key & J_B){st_main_page=st_main_restart_origin;draw();}
        else if(key & (J_A|J_START))start_new();
        return;
    }
    if(st_main_page==PAGE_NAME){
        uint8_t result=st_name_editor_key(st_main_setup_name,key);
        if(result==ST_NAME_STAY)return;
        if(result==ST_NAME_EXIT)st_main_page=PAGE_SETUP;
        draw();return;
    }
    if(st_main_page==PAGE_SETUP){
        uint8_t previous=st_main_setup_selection,old_remaining=st_main_setup_points_remaining(),
                old_difficulty=st_main_setup_difficulty,remaining;
        if(key & J_SELECT){st_name_editor_begin(ticks);st_main_page=PAGE_NAME;draw();return;}
#ifdef ST_ACHIEVEMENT_REVIEW
        if(st_edit_setup(key,previous)){draw();return;}
#else
        {
            if(key & J_UP)st_main_setup_selection=st_main_setup_selection?st_main_setup_selection-1u:4u;
            if(key & J_DOWN)st_main_setup_selection=(uint8_t)((st_main_setup_selection+1u)%5u);
        }
        if(st_main_setup_selection<4u){
            if((key & J_LEFT) && st_main_setup_skills[st_main_setup_selection]>1u)st_main_setup_skills[st_main_setup_selection]--;
            if((key & J_RIGHT) && st_main_setup_skills[st_main_setup_selection]<10u &&
                st_main_setup_points_remaining()>0u)st_main_setup_skills[st_main_setup_selection]++;
        }else{
            if((key & J_LEFT) && st_main_setup_difficulty>0u)st_main_setup_difficulty--;
            if((key & J_RIGHT) && st_main_setup_difficulty<4u)st_main_setup_difficulty++;
        }
#endif
        remaining=st_main_setup_points_remaining();
        if(remaining!=old_remaining)st_audio_play(!remaining?ST_AUDIO_READY:
            remaining<old_remaining?ST_AUDIO_POINT_UP:ST_AUDIO_POINT_DOWN);
        if(key & (J_A|J_START)){
#ifdef ST_ACHIEVEMENT_REVIEW
            if(st_setup_valid()){request_new();return;}
#else
            if(!remaining){request_new();return;}
#endif
            st_audio_play(ST_AUDIO_DENIED);
        }
        if(previous!=st_main_setup_selection || remaining!=old_remaining || old_difficulty!=st_main_setup_difficulty)
            st_update_setup(st_main_setup_skills,st_main_setup_difficulty,previous,st_main_setup_selection,remaining,old_remaining);
        return;
    }
    if(st_main_page==PAGE_ENDING || st_main_page==PAGE_RANKINGS){
        if(st_main_page==PAGE_ENDING && (key & J_B)){
            st_main_page=PAGE_TITLE;draw();return;
        }
        if(st_main_page==PAGE_ENDING && (key & J_START)){
            request_new();
            return;
        }
        if(key & (J_A|J_B|J_START)){
            if(st_main_page==PAGE_RANKINGS)st_sram_load_scores(&st_main_scores);
            st_main_page=st_main_page==PAGE_ENDING && (key & J_A) ? PAGE_RANKINGS : PAGE_TITLE;
            draw();
        }
        return;
    }
    if(st_main_page==PAGE_LIFETIME){if(key&(J_B|J_LEFT)){st_main_page=PAGE_STATS;draw();}return;}
    if(st_main_page==PAGE_STATS){
        if(key&(J_B|J_RIGHT)){st_main_page=key&J_B?PAGE_CAREER:PAGE_LIFETIME;draw();}
        return;
    }
    if(st_main_page==PAGE_CAREER || st_main_page==PAGE_RETIRE){
        if(key & J_B)st_main_page=st_main_page==PAGE_CAREER ? PAGE_HUB : PAGE_CAREER;
        else if(st_main_page==PAGE_CAREER && (key & J_RIGHT))st_main_page=PAGE_STATS;
        else if(st_main_page==PAGE_CAREER && (key & J_SELECT)){st_main_quest_return=st_main_page;st_main_quest_cursor=0u;st_main_page=PAGE_QUEST_LOG;}
        else if(key & J_A){
            if(st_main_page==PAGE_CAREER)st_main_page=PAGE_RETIRE;
            else if(st_career_finish(&st_main_game,&st_main_scores,ST_CAREER_RETIRED)){
                save_result(ST_AUDIO_RETIRE);
            }
        }
        draw();
        return;
    }
#ifdef ST_ACHIEVEMENT_REVIEW
    press_flight(key);
}
static void press_flight(uint8_t key){
#endif
    if(st_main_page==PAGE_ENCOUNTER){
        uint8_t actions[4],count,act,i;
        if(key & J_START){
            manual_save();
            draw();return;
        }
        if(st_main_enc_confirm && (key & J_B)){st_main_enc_confirm=0u;draw();return;}
        if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT))st_main_enc_confirm=0u;
        count=st_game_encounter_options(&st_main_game,actions,&st_main_enc_good);
        if(st_main_enc_choice>=count)st_main_enc_choice=0u;
        if(key & J_UP)st_main_enc_choice=st_main_enc_choice ? st_main_enc_choice-1u : count-1u;
        if(key & J_DOWN)st_main_enc_choice=(uint8_t)((st_main_enc_choice+1u)%count);
        if((key & (J_UP|J_DOWN|J_LEFT|J_RIGHT)) && st_main_enc_feedback!=ST_ENC_OUTCOME_STILL_FIGHTING)
            st_main_enc_feedback=ST_ENC_OUTCOME_ADVANCED;
        act=actions[st_main_enc_choice];
        if((act==ST_ENC_ACTION_JETTISON || act==ST_ENC_ACTION_PLUNDER) && (key & (J_LEFT|J_RIGHT)))
            (void)st_game_encounter_select_good(&st_main_game,act,(key & J_RIGHT)!=0u,1u,&st_main_enc_good);
        if(key & (J_A|J_B|J_SELECT)){
            /* A on the selected action is one round. Shortcut SELECT/B
             * starts opted-in repetition; confirmation preserves intent. */
            if(!st_main_enc_confirm)enc_one=(uint8_t)!!((key&J_A) && !(key&(J_B|J_SELECT)));
            if(st_main_enc_confirm){
                if(!(key & J_A)){draw();return;}
                act=st_main_enc_confirm-1u;
            }else{
                if(key & J_B){
                    act=st_game_encounter_back_action(actions,count);
                    if(act==ST_ENC_ACTION_NO_SHORTCUT){draw();return;}
                }else if(key & J_SELECT){
                    i=st_game_encounter_action_index(actions,count,ST_ENC_ACTION_ATTACK);
                    if(i==ST_ENC_ACTION_NO_SHORTCUT){st_audio_play(ST_AUDIO_DENIED);return;}
                    act=ST_ENC_ACTION_ATTACK;
                }
            }
            /* Recheck the actual action, including a pending confirmation.
             * Disabled choices retain their position; never dispatch a new
             * action merely because a contact's posture changed. */
            i=st_game_encounter_action_index(actions,count,act);
            if(i==ST_ENC_ACTION_NO_SHORTCUT){st_main_enc_confirm=0u;draw();return;}
            if(st_game_encounter_action_status(&st_main_game,act)!=ST_ENC_READY){
                st_main_enc_choice=i;st_main_enc_confirm=0u;
                st_main_enc_feedback=ST_ENC_OUTCOME_INVALID;
                st_audio_play(ST_AUDIO_DENIED);
                st_draw_encounter_menu(&st_main_game,st_main_enc_feedback,&st_main_enc_choice,&st_main_enc_good,0u,1u);
                return;
            }
            if(!st_main_enc_confirm && st_game_encounter_needs_confirmation(&st_main_game,act)){
                st_main_enc_confirm=act+1u;st_main_enc_choice=i;
                draw();return;
            }
            st_main_enc_confirm=0u;
            if((act==ST_ENC_ACTION_JETTISON || act==ST_ENC_ACTION_PLUNDER) && st_game_encounter_select_good(&st_main_game,act,1u,0u,&st_main_enc_good)){
                st_main_dumping=act==ST_ENC_ACTION_PLUNDER?3u:2u;st_main_quantity=1u;st_main_page=PAGE_TRADE;
                draw();return;
            }
            if(act==ST_ENC_ACTION_BUY || act==ST_ENC_ACTION_SELL){
                st_main_dumping=act==ST_ENC_ACTION_BUY?4u:5u;st_main_quantity=st_main_max_trade_quantity()?1u:0u;st_main_page=PAGE_TRADE;
                draw();return;
            }
            resolve_encounter_action(act);
        }else if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT)){
            /* Browsing is not a combat round: retain art, gauges and last hit. */
            st_draw_encounter_menu(&st_main_game,st_main_enc_feedback,&st_main_enc_choice,&st_main_enc_good,st_main_enc_confirm,1u);
            return;
        }
        draw();return;
    }
    if(st_main_page==PAGE_SERVICE_TIP){
        /* Default Yes; B always declines. Only a new explicit A can opt in. */
        if(key & (J_A|J_B)){
            st_service_tip_answer(&st_main_game,st_service_tip_pending(&st_main_game),(uint8_t)(!(key&J_B)&&st_main_tip_yes));
            mark_dirty();st_main_tip_yes=1u;
            if(!st_service_tip_pending(&st_main_game)){st_clear_service_tip();st_main_page=tip_return;}
        }else if(key & (J_UP|J_LEFT))st_main_tip_yes=1u;
        else if(key & (J_DOWN|J_RIGHT))st_main_tip_yes=0u;
        draw();return;
    }
    /* Normal map START switches scale; the global save shortcut
     * otherwise keeps its original behavior (including singularity). */
    if((key & J_START) && !(st_main_page==PAGE_MAP && !st_main_jump_mode)){
        if(!manual_save())return;
        st_main_page=st_main_game.encounter.active?PAGE_ENCOUNTER:PAGE_HUB;st_main_dumping=0u;draw();return;
    }
    if(st_main_page==PAGE_HUB){
        if(key & J_B){enter_port_map(1u);draw();return;}
        if(key & J_UP)st_main_menu_item=st_main_menu_item?st_main_menu_item-1:HUB_ITEMS-1u;
        if(key & J_DOWN)st_main_menu_item=(uint8_t)((st_main_menu_item+1u)%HUB_ITEMS);
        if(key & (J_A|J_LEFT|J_RIGHT)){
            if(key & J_LEFT)st_main_menu_item=0u;
            else if(key & J_RIGHT)st_main_menu_item=1u;
            st_main_page=menu_pages[st_main_menu_item];
            /* Navigator opens nearby destinations. RIGHT still gives
             * direct access to the full galaxy, including technology. */
            if(st_main_page==PAGE_MAP)enter_port_map(!(key&J_RIGHT));
            if(st_main_page==PAGE_BANK)st_main_bank_feedback=0u;
            if(st_main_page==PAGE_SERVICE){st_main_service_choice=2u;service_return=PAGE_HUB;st_main_service_done=0u;}
        }else if(key & J_SELECT){
#ifdef ST_HUB_RESIDENT_REFERENCE
            st_main_terminal_report_roundtrip=ST_HUB_FULL_SCENE(st_main_game.galaxy.systems[st_main_game.current].market.tech);
#endif
            st_main_page=PAGE_PORT_REPORT;
        }
    }else if(st_main_page==PAGE_PORT_REPORT){
        if(key & J_B)st_main_page=PAGE_HUB;
        else if(key & J_RIGHT){st_main_quest_return=st_main_page;st_main_quest_cursor=0u;st_main_page=PAGE_QUEST_LOG;}
        else if(key & J_UP){st_main_flight_option=0u;st_main_page=PAGE_FLIGHT_OPTIONS;}
        else if(key & J_SELECT){
            st_main_news_index=0u;st_main_news_feedback=ST_TRADE_NONE;st_main_page=PAGE_NEWS;
            if((st_main_game.preferences&ST_PREF_NEWS_AUTO) && !st_main_game.news_paid){
                st_main_news_feedback=st_news_buy(&st_main_game);
                if(st_main_news_feedback==ST_TRADE_OK)mark_dirty();
            }
        }
        else if(key & J_LEFT){st_main_roster_selected=st_main_roster_confirm=0u;st_main_roster_feedback=ST_TRADE_NONE;st_main_page=PAGE_ROSTER;}
        else if((key & J_A) && st_campaign_event(&st_main_game)!=ST_EVENT_NONE){
#ifdef ST_ACHIEVEMENT_REVIEW
            st_offer_return=PAGE_PORT_REPORT;
#endif
            st_main_campaign_feedback=255u;st_main_page=PAGE_SPECIAL;
        }
    }else if(st_main_page==PAGE_FLIGHT_OPTIONS){
        if(key & J_B)st_main_page=PAGE_PORT_REPORT;
        else if(key & J_SELECT){
            help_return=PAGE_FLIGHT_OPTIONS;st_flight_help_begin(1u);st_main_page=PAGE_FLIGHT_HELP;
        }else if(key & J_UP)st_main_flight_option=st_main_flight_option?st_main_flight_option-1u:ST_PREF_COUNT;
        else if(key & J_DOWN)st_main_flight_option=(uint8_t)((st_main_flight_option+1u)%(ST_PREF_COUNT+1u));
        else if(st_main_flight_option==ST_PREF_COUNT){
            uint8_t previous=st_main_game.leave_empty;
            if((key & J_LEFT) && st_main_game.leave_empty)--st_main_game.leave_empty;
            else if((key & J_RIGHT) && st_main_game.leave_empty<ST_LEAVE_EMPTY_MAX)++st_main_game.leave_empty;
            else if(key & J_A)st_main_game.leave_empty=0u;
            if(st_main_game.leave_empty!=previous){mark_dirty();st_update_flight_option(&st_main_game,st_main_flight_option);}
            return;
        }else if(st_main_flight_option==ST_PREF_COUNT-1u && (key & (J_LEFT|J_RIGHT))){
            st_game_cycle_auto_speed(&st_main_game,(key & J_RIGHT)!=0u);
            mark_dirty();st_update_flight_option(&st_main_game,st_main_flight_option);return;
        }else if(key & J_A){
            uint16_t mask=(uint16_t)(1u<<st_main_flight_option);
            st_main_game.preferences^=mask;mark_dirty();
            st_audio_play((st_main_game.preferences&mask)?ST_AUDIO_SWITCH_ON:ST_AUDIO_SWITCH_OFF);
            if(st_main_flight_option<2u && (st_main_game.preferences&(1u<<st_main_flight_option)))
                st_service_tip_answer(&st_main_game,st_main_flight_option+1u,1u);
            st_update_flight_option(&st_main_game,st_main_flight_option);return;
        }
    }else if(st_main_page==PAGE_ROSTER){
        if(st_main_roster_confirm){
            if(key & J_B)st_main_roster_confirm=0u;
            else if(key & J_A){
                st_main_roster_feedback=st_mercenary_dismiss(&st_main_game,(uint8_t)(st_main_roster_selected-1u));
                st_main_roster_confirm=0u;
                st_audio_result(ST_AUDIO_DISMISS,st_main_roster_feedback==ST_TRADE_OK);
                if(st_main_roster_feedback==ST_TRADE_OK){save_active();}
            }
        }else if(key & J_B)st_main_page=PAGE_PORT_REPORT;
        else if(key & J_UP){st_main_roster_selected=st_main_roster_selected?st_main_roster_selected-1u:2u;st_main_roster_feedback=ST_TRADE_NONE;}
        else if(key & J_DOWN){st_main_roster_selected=(uint8_t)((st_main_roster_selected+1u)%3u);st_main_roster_feedback=ST_TRADE_NONE;}
        else if(key & J_A){
            if(st_main_roster_selected){
                if(st_main_game.mercenaries.aboard[st_main_roster_selected-1u])st_main_roster_confirm=1u;
            }else{
                st_main_roster_feedback=st_mercenary_hire(&st_main_game,st_mercenary_offer(&st_main_game));
                st_audio_result(ST_AUDIO_HIRE,st_main_roster_feedback==ST_TRADE_OK);
                if(st_main_roster_feedback==ST_TRADE_OK){save_active();}
            }
        }
    }else if(st_main_page==PAGE_NEWS){
        uint8_t previous=st_main_news_index;
        uint8_t action;
#ifdef ST_ACHIEVEMENT_REVIEW
        if(key==J_SELECT && st_main_game.news_paid && st_ach_live_legacy_available(&st_main_game,1u)){
            if(st_ach_live_legacy_open(&st_main_game,1u))mark_dirty();
            st_main_legacy_return=PAGE_NEWS;st_main_page=PAGE_LEGACY;draw();return;
        }
#endif
        action=st_news_input(&st_main_game,key,&st_main_news_index,&st_main_news_feedback);
        if(action==ST_NEWS_INPUT_STAY && previous==st_main_news_index)return;
        if(action==ST_NEWS_INPUT_EXIT)st_main_page=PAGE_PORT_REPORT;
        else if(action==ST_NEWS_INPUT_BOUGHT){
            st_audio_result(ST_AUDIO_PAPER,1u);
            mark_dirty();st_news_turn();
        }else if(action==ST_NEWS_INPUT_REFUSED)st_audio_result(ST_AUDIO_PAPER,0u);
        else if(action==ST_NEWS_INPUT_TURN){st_audio_play(ST_AUDIO_PAPER);st_news_turn();}
#ifdef ST_ACHIEVEMENT_REVIEW
    }else if(st_main_page==PAGE_LEGACY){
        if(key & J_B)st_main_page=st_main_legacy_return;
        else if(key==J_A && st_ach_live_legacy_action(&st_main_game)){
            /* Filing may have removed the last card on the current page. */
            st_main_quest_cursor=0u;
            ST_PRECACHE_VALIDATE();
            mark_dirty();st_audio_play(ST_AUDIO_QUEST);
        }
#endif
    }else if(st_main_page==PAGE_QUEST_LOG){
        st_main_quest_key(key);return;
    }else if(st_main_page==PAGE_TRACK){
        uint8_t prior=st_main_tracked_world,previous=st_main_track_cursor;
        if(st_tracking_key(&st_main_game,key,&st_main_track_cursor,&st_main_tracked_world)){
            if(prior!=st_main_tracked_world){
                st_map_pin(&st_main_game,st_main_tracked_world,0u);
                st_audio_play(st_main_tracked_world==ST_SYSTEMS?ST_AUDIO_UNTRACK:ST_AUDIO_TRACK);
            }
            ST_PRECACHE_VALIDATE();st_main_page=PAGE_QUEST_LOG;
        }else if(key==J_UP || key==J_DOWN){
            st_move_tracking_cursor(previous,st_main_track_cursor);
            return;
        }
    }else if(st_main_page==PAGE_SPECIAL){
#ifdef ST_ACHIEVEMENT_REVIEW
        if(key & J_B)st_main_page=st_offer_return;
        else if(key==J_A && st_main_campaign_feedback!=ST_TRADE_OK){
#else
        if(key & J_B)st_main_page=PAGE_PORT_REPORT;
        else if((key & J_A) && st_main_campaign_feedback!=ST_TRADE_OK){
#endif
            uint8_t event=st_campaign_event(&st_main_game);
            if(event==ST_EVENT_MOON_CLAIM &&
               st_career_finish(&st_main_game,&st_main_scores,ST_CAREER_CHARTERED)){
                save_result(ST_AUDIO_MOON);
            }else{
                st_main_campaign_feedback=st_campaign_accept(&st_main_game);
                st_audio_quest(event,st_main_campaign_feedback);
                if(st_main_campaign_feedback==ST_TRADE_OK){
                    ST_PRECACHE_VALIDATE();
                    save_active();
                    draw();st_delivery_mark(event);return;
                }
            }
        }
    }else{
        press_trade_and_travel(key);
        return;
    }
    draw();
}

/* Keep the transaction and travel branches in a separate function so
 * SDCC can allocate registers for each half of the dispatcher separately.
 * The caller already queued the generic button sound. */
static void press_trade_and_travel(uint8_t key){
    uint8_t limit;
#ifdef ST_ACHIEVEMENT_REVIEW
    if((st_main_page==PAGE_MARKET || st_main_page==PAGE_AVERAGE) && (key==J_SELECT || key==J_B)){
        uint8_t action=st_price_shortcut(key);
        if(action){if(action==1u)draw();return;}
    }
#endif
    if(st_main_page==PAGE_BANK){
        if(key & J_B)st_main_page=PAGE_HUB;
        else if(key & J_RIGHT){st_main_coverage_feedback=ST_TRADE_NONE;st_main_page=PAGE_COVERAGE;}
        else if(key & (J_UP|J_DOWN)){
            if(st_bank_edit_open(&st_main_game,&st_main_bank_edit,(uint8_t)((key & J_DOWN)!=0u)))st_main_page=PAGE_BANK_AMOUNT;
            else {st_main_bank_feedback=(key&J_DOWN)?ST_BANK_FEEDBACK_NO_REPAY:ST_BANK_FEEDBACK_NO_LOAN;st_audio_play(ST_AUDIO_DENIED);}
        }
        else if(key & (J_A|J_SELECT)){
            uint32_t amount=0;
            if(key & J_A)amount=st_game_borrow(&st_main_game,500u);
            else amount=st_game_repay(&st_main_game,500u);
            st_main_bank_feedback=amount ? (key & J_A ? ST_BANK_FEEDBACK_LOAN : ST_BANK_FEEDBACK_REPAID) :
                (key & J_A ? ST_BANK_FEEDBACK_NO_LOAN : ST_BANK_FEEDBACK_NO_REPAY);
            st_audio_result(st_main_bank_feedback==1u?ST_AUDIO_BORROW:ST_AUDIO_REPAY,amount!=0u);
            if(amount)mark_dirty();
        }
#ifndef ST_BANK_LEDGER_REFERENCE
        if(st_main_page==PAGE_BANK){
            st_refresh_bank(&st_main_game,st_main_bank_feedback);
            return;
        }
#endif
    }else if(st_main_page==PAGE_BANK_AMOUNT){
        if(key & J_B)st_main_page=PAGE_BANK;
        else if(key & J_A){
            st_main_bank_feedback=st_bank_edit_commit(&st_main_game,&st_main_bank_edit);
            st_audio_result(st_main_bank_feedback==1u?ST_AUDIO_BORROW:ST_AUDIO_REPAY,st_main_bank_feedback!=0u);
            if(st_main_bank_feedback)mark_dirty();
            st_main_page=PAGE_BANK;
        }else {st_bank_edit_key(&st_main_game,&st_main_bank_edit,key);return;}
    }else if(st_main_page==PAGE_COVERAGE){
        if(key & J_B)st_main_page=PAGE_BANK;
        else if(key & J_A){
            uint8_t cue=ST_AUDIO_POD;
            if(st_main_game.services.escape_pod){
                st_main_coverage_feedback=st_recovery_toggle_insurance(&st_main_game);
                cue=st_main_game.services.insurance?ST_AUDIO_SWITCH_ON:ST_AUDIO_SWITCH_OFF;
            }else st_main_coverage_feedback=st_recovery_buy_pod(&st_main_game);
            st_audio_result(cue,st_main_coverage_feedback==ST_TRADE_OK);
            if(st_main_coverage_feedback==ST_TRADE_OK){save_active();}
        }
    }else if(st_main_page==PAGE_MARKET){
#ifdef ST_MARKET_TAB_UPDATE
        /* A lone tab key preserves the cursor, inventory and screen.
         * Profit, chorded input and nonstandard displays use full draws. */
        if(!st_main_market_profit && (key==J_LEFT || key==J_RIGHT ||
           (key==J_SELECT && !st_main_tab_sell)) &&
           !SCX_REG && !SCY_REG && !(LCDC_REG&0x28u) && !(VBK_REG&1u)){
            st_main_tab_sell^=1u;
            st_draw_market_prices(&st_main_game,st_main_good,st_main_tab_sell);
            return;
        }
#endif
        if(key & J_UP)st_main_good=st_main_good?st_main_good-1:ST_GOODS-1;
        if(key & J_DOWN)st_main_good=(uint8_t)((st_main_good+1u)%ST_GOODS);
        if(key & (J_LEFT|J_RIGHT)){st_main_tab_sell^=1u;st_main_market_profit=0u;}
        if(key & J_B){if(st_main_market_profit)st_main_market_profit=0u;else st_main_page=PAGE_HUB;}
        else if((key & J_SELECT) && st_main_tab_sell){
            if(st_game_dump_limit(&st_main_game,st_main_good)){st_main_dumping=1u;st_main_quantity=1u;st_main_page=PAGE_TRADE;}
            else{st_audio_play(ST_AUDIO_DENIED);if(key==J_SELECT)return;}
        }else if(key & J_SELECT)st_main_tab_sell=1u;
        else if(key & J_A){
           st_main_dumping=0u;
           if(st_main_max_trade_quantity()>0){st_main_quantity=1;st_main_page=PAGE_TRADE;}
           else{st_audio_play(ST_AUDIO_DENIED);if(key==J_A)return;}
        }
    }else if(st_main_page==PAGE_TRADE){
        uint8_t previous=st_main_quantity;
        limit=st_main_max_trade_quantity();
        st_main_quantity=st_ui_quantity(st_main_quantity,limit,0);
        if(key & (J_B|J_A)){
           if(st_main_dumping>=4u){
               uint8_t act=ST_ENC_ACTION_IGNORE;
               if(!(key & J_B)){
                   /* Disabled confirmation must not become an implicit decline. */
                   if(!limit || !st_main_quantity){st_audio_play(ST_AUDIO_DENIED);return;}
                   act=st_main_dumping==4u?ST_ENC_ACTION_BUY:ST_ENC_ACTION_SELL;
                   st_main_enc_feedback=st_game_encounter_trade_amount(&st_main_game,act,st_main_enc_good,st_main_quantity);
               }
               else st_main_enc_feedback=st_game_encounter_action(&st_main_game,act);
               st_main_dumping=0u;st_main_enc_choice=0u;
               if(st_main_game.game_over){
                   (void)st_career_finish(&st_main_game,&st_main_scores,ST_CAREER_DEFEAT);
                   save_result(ST_AUDIO_LOSS);
               }else{
                   if(st_main_enc_feedback!=ST_ENC_OUTCOME_INVALID && !st_main_game.encounter.active)save_active();
                   st_main_page=st_arrival_page();
               }
               /* Preserve ordinary cancel feedback; a real terminal
                * arrival overrides even a cancelled trade proposal. */
               if(!st_main_game.game_over && (act!=ST_ENC_ACTION_IGNORE ||
                  arrival_cue(ST_AUDIO_CUE_COUNT)!=ST_AUDIO_CUE_COUNT))
                   encounter_result_audio(act);
               draw();return;
           }
           if((key & J_A) && !(key & J_B) && limit && st_main_quantity>0){
              uint8_t rc;
              if(st_main_dumping>=2u){
                  st_main_enc_feedback=st_main_dumping==2u?st_game_encounter_jettison(&st_main_game,st_main_enc_good,st_main_quantity):
                      st_game_encounter_plunder(&st_main_game,st_main_enc_good,st_main_quantity);
                  st_audio_encounter(st_main_enc_feedback,st_main_dumping==2u?ST_ENC_ACTION_JETTISON:ST_ENC_ACTION_PLUNDER);
                  if(st_main_enc_feedback!=ST_ENC_OUTCOME_INVALID && !st_main_game.encounter.active)save_active();
              }else{
                  if(st_main_dumping==1u)rc=st_game_dump(&st_main_game,st_main_good,st_main_quantity);
#ifdef ST_ACHIEVEMENT_REVIEW
                  else rc=st_ach_live_trade(&st_main_game,st_main_good,st_main_quantity,st_main_tab_sell);
#else
                  else if(st_main_tab_sell)rc=st_game_sell(&st_main_game,st_main_good,st_main_quantity);
                  else rc=st_game_buy(&st_main_game,st_main_good,st_main_quantity);
#endif
                  st_audio_result(st_main_dumping==1u?ST_AUDIO_DISCARD:
                      (st_main_tab_sell?ST_AUDIO_SELL:ST_AUDIO_TRADE),rc==ST_TRADE_OK);
                  if(rc==ST_TRADE_OK){
                      mark_dirty();
                      if(!st_main_dumping && st_main_tab_sell){
                          st_main_page=PAGE_MARKET;draw();
                          st_cinematic_detail(ST_DETAIL_SOLD);return;
                      }
                  }
              }
           }
           st_main_page=st_main_dumping>=2u?PAGE_ENCOUNTER:PAGE_MARKET;st_main_dumping=0u;
        }else if(key & J_SELECT)st_main_quantity=st_ui_quantity_toggle_max(st_main_quantity,limit);
        else{
            if(key & J_UP)st_main_quantity=st_ui_quantity(st_main_quantity,limit,1);
            if(key & J_DOWN)st_main_quantity=st_ui_quantity(st_main_quantity,limit,-1);
            if(key & J_RIGHT)st_main_quantity=st_ui_quantity(st_main_quantity,limit,5);
            if(key & J_LEFT)st_main_quantity=st_ui_quantity(st_main_quantity,limit,-5);
        }
        if(st_main_page==PAGE_TRADE){
            if(previous!=st_main_quantity)st_draw_trade_values(&st_main_game,st_main_dumping>=2u?st_main_enc_good:st_main_good,(uint8_t)(st_main_dumping==5u || (!st_main_dumping && st_main_tab_sell)),st_main_quantity,limit,1u,st_main_trade_price());
            return;
        }
    }else if(st_main_page==PAGE_MAP){
        uint8_t previous_target=st_main_target,previous_mode=st_main_jump_mode;
        if(key & J_B){
            if(st_main_map_local)st_hide_local_chart();
            st_main_page=st_main_quest_map_return?PAGE_QUEST_LOG:PAGE_HUB;
            st_main_jump_mode=st_main_map_local=0u;
        }
        else if((key & J_START) && !st_main_jump_mode){
            if(st_main_map_local)st_hide_local_chart();
            st_main_map_local^=1u;draw();return;
        }
        else if(key & J_SELECT){
            if(st_main_map_local){st_hide_local_chart();st_main_map_local=0u;}
            st_main_jump_mode=st_map_view_next(st_main_jump_mode,st_main_game.experiment_status==ST_EX_READY);
            if(!route_target(st_main_game.current,st_main_target)){st_main_target=st_main_game.current;choose_target(1);}
            draw();return;
        }
        else if(key & J_UP)choose_target(0);
        else if(key & J_DOWN)choose_target(1);
        else if(key & (J_LEFT|J_RIGHT)){
            if(st_main_jump_mode){
                uint8_t count=10u;
                while(count--)choose_target((key & J_RIGHT)!=0u);
#ifdef ST_ACHIEVEMENT_REVIEW
            }else st_main_target=st_map_side_target(&st_main_game,st_main_target,(key & J_RIGHT)!=0u,st_main_map_local);
#else
            }else st_main_target=st_map_next_quest(&st_main_game,st_main_target,(key & J_RIGHT)!=0u);
#endif
        }
        else if((key & J_A) && route_target(st_main_game.current,st_main_target)){
            if(st_main_map_local)st_hide_local_chart();
            st_main_warp_error=ST_TRADE_OK;st_main_page=PAGE_WARP;
        }
        if(st_main_page==PAGE_MAP && st_main_jump_mode==previous_mode){
            if(st_main_target!=previous_target){
                if(st_main_map_local)st_move_local_target(&st_main_game,st_main_target);
                else st_move_galaxy_target(&st_main_game,st_main_target,st_main_jump_mode,st_main_tracked_world);
            }
            return;
        }
    }else if(st_main_page==PAGE_AVERAGE){
        if(key & J_B)st_main_page=PAGE_WARP;
        else if(key & (J_UP|J_DOWN)){
            uint8_t previous=st_main_target;
            choose_target((key & J_UP)?0u:1u);
            if(st_main_target==previous)return;
            /* The new destination needs fresh quotes and a fresh voyage
             * review; keep the comparison and navigation modes intact. */
            st_main_warp_error=ST_TRADE_OK;
        }
        else if(key & (J_A|J_LEFT|J_RIGHT)){
            st_main_average_difference^=1u;st_main_game.preferences^=ST_PREF_PRICE_DIFF;mark_dirty();
            st_update_average_prices(&st_main_game,st_main_average_difference);
            return;
        }else return;
    }else if(st_main_page==PAGE_WARP){
        if(key & J_B)st_main_page=PAGE_MAP;
        else if(key & J_SELECT){
#ifdef ST_ACHIEVEMENT_REVIEW
            st_market_from_route=1u;
#endif
            st_main_average_difference=(uint8_t)((st_main_game.preferences&ST_PREF_PRICE_DIFF)!=0u);st_main_page=PAGE_AVERAGE;
        }
        else if(key & J_A){
            uint8_t rc,engine=st_main_jump_mode?ST_AUDIO_SINGULARITY:ST_AUDIO_WARP;
#ifndef ST_HUB_RESIDENT_REFERENCE
            /* Quiet voyages may skip the arrival draw completely. */
            st_main_terminal_report_roundtrip=0u;
#endif
#if defined(ST_LOCAL_CACHE_ENABLED) && !defined(ST_LOCAL_PRECACHE_PREVIEW)
            st_local_cache_reset();
#endif
#ifdef ST_ACHIEVEMENT_REVIEW
            rc=st_ach_live_travel(&st_main_game,st_main_target,st_main_jump_mode,st_main_warp_error==ST_TRAVEL_WILD_UNARMED);
#else
            rc=st_main_warp_error==ST_TRAVEL_WILD_UNARMED ? st_game_travel_dismiss_wild(&st_main_game,st_main_target,st_main_jump_mode) :
                st_main_jump_mode ? st_game_singularity(&st_main_game,st_main_target) : st_game_travel(&st_main_game,st_main_target);
#endif
            if(rc==ST_TRADE_OK){
#ifdef ST_MAP_VISIT_CACHE
                st_map_visit_reset();
#endif
#if defined(ST_LOCAL_CACHE_ENABLED) && defined(ST_LOCAL_PRECACHE_PREVIEW)
                st_local_cache_reset();
#endif
                if(st_main_game.game_over){
                    (void)st_career_finish(&st_main_game,&st_main_scores,ST_CAREER_DEFEAT);
                    save_result(ST_AUDIO_LOSS);
                    draw();return;
                }
                st_main_jump_mode=st_main_map_local=0u;
                st_main_enc_choice=0u;st_main_enc_good=0u;st_main_enc_feedback=ST_ENC_OUTCOME_ADVANCED;
                st_main_page=st_arrival_page();
                st_main_target=st_main_game.current;
                /* Save the generated voyage/contact before player input. */
                save_active();
                st_main_drawn_encounter_round=0;
                st_main_arrival_frames=st_cinematic_reduced_motion() ? 0u : ST_CINEMATIC_DURATION;
                st_audio_play(st_main_arrival_frames?engine:arrival_cue(engine));
            }
            else {
                st_audio_play(ST_AUDIO_DENIED);
                if(rc==ST_TRAVEL_DEBT_LIMIT || rc==ST_TRAVEL_NO_FUNDS || rc==ST_TRAVEL_WILD_UNARMED){st_main_warp_error=rc;st_main_page=PAGE_WARP;}
                else st_main_page=PAGE_MAP; /* failed travel leaves all state intact */
            }
        }
    }else if(st_main_page==PAGE_SHIP){
        if(key & J_UP)st_main_ship_menu=st_main_ship_menu?st_main_ship_menu-1u:st_main_ship_item_count()-1u;
        if(key & J_DOWN)st_main_ship_menu=(uint8_t)((st_main_ship_menu+1u)%st_main_ship_item_count());
        if(key & J_B){st_main_page=PAGE_HUB;st_main_ship_feedback=255;}
        else if(key & J_RIGHT){st_main_service_choice=2u;service_return=PAGE_SHIP;st_main_service_done=0u;st_main_page=PAGE_SERVICE;}
        else if(key & J_SELECT){gear_return=st_main_page;st_main_page=PAGE_EQUIPMENT_OVERVIEW;}
        else if(key & J_A){
            st_main_ship_feedback=255;
            if(st_main_ship_menu==0u)st_main_ship_feedback=st_game_refuel(&st_main_game,st_game_fuel_tanks(&st_main_game));
            else if(st_main_ship_menu==1u)st_main_ship_feedback=st_game_repair(&st_main_game,65535u);
            else if(st_main_ship_menu==2u){st_main_chosen_ship=st_main_game.ship_type<ST_BUYABLE_SHIPS?st_main_game.ship_type:ST_SHIP_GNAT;st_main_ship_details=0u;st_main_page=PAGE_SHIP_LIST;}
            else if(st_main_ship_menu==3u)st_main_page=PAGE_GEAR_LIST;
            else if(st_main_ship_menu==4u){st_main_gear_manage_return=0u;st_main_sell_category=0u;st_main_gear_slot=0u;st_main_page=PAGE_GEAR_SELL;}
            else{
                for(st_main_crew_role=0u;st_main_crew_role<ST_CREW_ROLES;st_main_crew_role++)
                    if(st_crew_has_role(&st_main_game,st_main_crew_role))break;
                if(st_main_crew_role<ST_CREW_ROLES)st_main_page=PAGE_CREW;
            }
            if(st_main_ship_menu<2u)st_audio_result(st_main_ship_menu?ST_AUDIO_REPAIR:ST_AUDIO_FUEL,st_main_ship_feedback==ST_TRADE_OK);
            if(st_main_ship_feedback==ST_TRADE_OK){
                ST_PRECACHE_VALIDATE();
                mark_dirty();
                if(st_main_ship_menu<2u){st_service_tip_note_manual(&st_main_game,st_main_ship_menu+1u);maybe_service_tip();}
            }
#ifndef ST_SERVICE_REDRAW_REFERENCE
            /* Combined direction+A can change the selected row; use
             * full redraw for that input, keeping original action order. */
            if(st_main_page==PAGE_SHIP && st_main_ship_menu<2u && !(key & (J_UP|J_DOWN))){
                st_refresh_shipyard(&st_main_game,st_main_ship_menu,st_main_ship_feedback);
                return;
            }
#endif
        }
    }else if(st_main_page==PAGE_SERVICE){
        uint8_t changed=0u;
        if(key & J_B)st_main_page=service_return;
        else if(key & J_UP){st_main_service_choice=st_main_service_choice?st_main_service_choice-1u:2u;st_main_service_done=0u;}
        else if(key & J_DOWN){st_main_service_choice=(uint8_t)((st_main_service_choice+1u)%3u);st_main_service_done=0u;}
        else if(key & J_A){
            changed=st_game_service_apply(&st_main_game,st_main_service_choice+1u);
            st_audio_result(st_main_service_choice==2u?ST_AUDIO_SERVICE:
                (st_main_service_choice?ST_AUDIO_REPAIR:ST_AUDIO_FUEL),changed);
            if(changed){
                ST_PRECACHE_VALIDATE();mark_dirty();st_main_service_done=1u;maybe_service_tip();
            }
        }
#ifndef ST_SERVICE_REDRAW_REFERENCE
        if(st_main_page==PAGE_SERVICE){
            st_refresh_service(&st_main_game,st_main_service_choice,st_main_service_done,changed);
            return;
        }
#endif
    }else if(st_main_page==PAGE_EQUIPMENT_OVERVIEW){
        if(key & J_B)st_main_page=gear_return;
    }else if(st_main_page==PAGE_CREW){
        if(key & (J_UP|J_DOWN))st_main_ship_feedback=255;
        if(key & J_UP)st_main_crew_role=st_main_crew_role ? (uint8_t)(st_main_crew_role-1u) : ST_CREW_ROLES-1u;
        if(key & J_DOWN)st_main_crew_role=(uint8_t)((st_main_crew_role+1u)%ST_CREW_ROLES);
        if(key & J_B){st_main_page=PAGE_SHIP;st_main_ship_feedback=255;}
        else if(key & J_A){
            st_main_ship_feedback=st_crew_dismiss(&st_main_game,st_main_crew_role);
            st_audio_result(ST_AUDIO_DISMISS,st_main_ship_feedback==ST_TRADE_OK);
            if(st_main_ship_feedback==ST_TRADE_OK){
                save_active();
                if(!st_main_game.services.crew_roles){st_main_ship_menu=0u;st_main_page=PAGE_SHIP;}
            }
        }
    }else if(st_main_page==PAGE_SHIP_LIST){
        if(key & J_UP)st_main_chosen_ship=st_main_chosen_ship?st_main_chosen_ship-1u:ST_BUYABLE_SHIPS-1u;
        if(key & J_DOWN)st_main_chosen_ship=(uint8_t)((st_main_chosen_ship+1u)%ST_BUYABLE_SHIPS);
        if(key & J_B)st_main_page=PAGE_SHIP;
        else if(key & J_SELECT)st_main_ship_details^=1u;
        else if(key & J_A && st_main_chosen_ship!=st_main_game.ship_type){
            st_main_ship_keep=st_game_ship_transfer_mask(&st_main_game,st_main_chosen_ship);st_main_page=PAGE_SHIP_CONFIRM;
        }
        /* Details and trade review share the resident hangar. Combined
         * inputs that also change hull still take the full draw path. */
        if(!(key&(J_UP|J_DOWN|J_B))){
            st_draw_ship_offer(&st_main_game,st_main_chosen_ship,
                st_main_page==PAGE_SHIP_CONFIRM?ST_OFFER_CONFIRM:st_main_ship_details,st_main_ship_keep,ST_SHOWCASE_PANEL);
            return;
        }
    }else if(st_main_page==PAGE_SHIP_CONFIRM){
        if(key & J_B)st_main_page=PAGE_SHIP_LIST;
        else if(key & (J_LEFT|J_RIGHT)){
            uint8_t available=st_game_ship_transfer_mask(&st_main_game,st_main_chosen_ship);
            do{st_main_ship_keep=(uint8_t)((st_main_ship_keep+(key & J_RIGHT ? 1u : 7u))&7u);}while(st_main_ship_keep&~available);
        }else if(key & J_A){
            st_main_ship_feedback=st_game_purchase_ship_selected(&st_main_game,st_main_chosen_ship,st_main_ship_keep);
            st_audio_result(ST_AUDIO_SHIP,st_main_ship_feedback==ST_TRADE_OK);
            if(st_main_ship_feedback==ST_TRADE_OK){
                ST_PRECACHE_VALIDATE();
                save_active();
                /* Map entry revalidates the remembered destination. */
                st_main_page=PAGE_SHIP;
            }else st_main_page=PAGE_SHIP_LIST;
        }
        if(st_main_page!=PAGE_SHIP){
            st_draw_ship_offer(&st_main_game,st_main_chosen_ship,
                st_main_page==PAGE_SHIP_CONFIRM?ST_OFFER_CONFIRM:st_main_ship_details,st_main_ship_keep,ST_SHOWCASE_PANEL);
            return;
        }
    }else if(st_main_page==PAGE_GEAR_LIST){
        if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT))st_main_ship_feedback=255u;
        if(key & J_LEFT)st_main_gear_category=st_main_gear_category?st_main_gear_category-1u:2u,st_main_gear_item=0u;
        if(key & J_RIGHT)st_main_gear_category=(uint8_t)((st_main_gear_category+1u)%3u),st_main_gear_item=0u;
        if(key & J_UP)st_main_gear_item=st_main_gear_item?st_main_gear_item-1u:(uint8_t)(item_count()-1u);
        if(key & J_DOWN)st_main_gear_item=(uint8_t)((st_main_gear_item+1u)%item_count());
        if(key & J_B)st_main_page=PAGE_SHIP;
        else if(key & J_SELECT){gear_return=st_main_page;st_main_page=PAGE_EQUIPMENT_OVERVIEW;}
        else if(key & J_A){
            uint8_t status=st_game_equipment_buy_status(&st_main_game,st_main_gear_category,ST_SHOP_ITEM(st_main_gear_category,st_main_gear_item));
            if(status==ST_TRADE_OK)st_main_page=PAGE_GEAR_CONFIRM;
            else{
                uint8_t slot=st_equipment_manage_slot(&st_main_game,st_main_gear_category,status);
                if(slot<ST_SLOTS){
                    st_main_sell_category=st_main_gear_category;st_main_gear_slot=slot;
                    st_main_gear_manage_return=1u;st_main_ship_feedback=255u;st_main_page=PAGE_GEAR_SELL;
                }else st_audio_play(ST_AUDIO_DENIED);
            }
        }
        else if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT)){
            st_draw_equipment_buy(&st_main_game,st_main_gear_category,st_main_gear_item,0u,st_main_ship_feedback,
                (key & (J_LEFT|J_RIGHT))?2u:1u);return;
        }
    }else if(st_main_page==PAGE_GEAR_CONFIRM){
        if(key & J_B)st_main_page=PAGE_GEAR_LIST;
        else if(key & J_A){
            st_main_ship_feedback=st_game_buy_equipment(&st_main_game,st_main_gear_category,ST_SHOP_ITEM(st_main_gear_category,st_main_gear_item));
            st_audio_result(ST_AUDIO_EQUIP,st_main_ship_feedback==ST_TRADE_OK);
            if(st_main_ship_feedback==ST_TRADE_OK){ST_PRECACHE_VALIDATE();save_active();}
            st_main_page=PAGE_GEAR_LIST;
        }
    }else if(st_main_page==PAGE_GEAR_SELL){
        if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT))st_main_ship_feedback=255u;
        if(key & J_LEFT)st_main_sell_category=st_main_sell_category?st_main_sell_category-1u:2u,st_main_gear_slot=0u;
        if(key & J_RIGHT)st_main_sell_category=(uint8_t)((st_main_sell_category+1u)%3u),st_main_gear_slot=0u;
        if(key & J_UP)st_main_gear_slot=st_main_gear_slot?st_main_gear_slot-1u:ST_SLOTS-1u;
        if(key & J_DOWN)st_main_gear_slot=(uint8_t)((st_main_gear_slot+1u)%ST_SLOTS);
        if(key & J_B){
            st_main_page=st_main_gear_manage_return?PAGE_GEAR_LIST:PAGE_SHIP;
            if(st_main_gear_manage_return)st_main_ship_feedback=255u;
        }
        else if(key & J_SELECT){gear_return=st_main_page;st_main_page=PAGE_EQUIPMENT_OVERVIEW;}
        else if(key & J_A){
            uint32_t refund;
            if(st_game_equipment_sell_quote(&st_main_game,st_main_sell_category,st_main_gear_slot,&refund)==ST_TRADE_OK)
                st_main_page=PAGE_GEAR_SELL_CONFIRM;
            else st_audio_play(ST_AUDIO_DENIED);
        }else if(key & (J_UP|J_DOWN|J_LEFT|J_RIGHT)){
            st_draw_equipment_sell(&st_main_game,st_main_sell_category,st_main_gear_slot,0u,st_main_ship_feedback,1u);return;
        }
    }else if(st_main_page==PAGE_GEAR_SELL_CONFIRM){
        if(key & J_B)st_main_page=PAGE_GEAR_SELL;
        else if(key & J_A){
            st_main_ship_feedback=st_game_sell_equipment(&st_main_game,st_main_sell_category,st_main_gear_slot);
            st_audio_result(ST_AUDIO_SELL,st_main_ship_feedback==ST_TRADE_OK);
            if(st_main_ship_feedback==ST_TRADE_OK){ST_PRECACHE_VALIDATE();save_active();}
            st_main_page=PAGE_GEAR_SELL;
        }
    }
    draw();
}
/* Explicit allowlist: no repeated tab toggles, combat shortcuts, or
 * confirmation-screen actions. Modal roster dismissal disables navigation. */
static uint8_t repeat_mask(void){
    if(st_main_arrival_frames)return 0u;
    if(st_main_page==PAGE_FLIGHT_HELP)return st_practice_repeat();
#ifdef ST_ACHIEVEMENT_REVIEW
    if(st_main_page==PAGE_FRONTIER && st_desk.tab==FD_MARKET)
        return st_desk.quantity?J_UP|J_DOWN|J_LEFT|J_RIGHT:J_UP|J_DOWN;
#endif
    if(st_main_page==PAGE_TRADE || st_main_page==PAGE_BANK_AMOUNT || st_main_page==PAGE_NAME || st_main_page==PAGE_GEAR_LIST || st_main_page==PAGE_GEAR_SELL ||
       st_main_page==PAGE_SETUP || (st_main_page==PAGE_ENCOUNTER && !st_main_enc_auto && !st_main_enc_confirm) ||
       (st_main_page==PAGE_FLIGHT_OPTIONS && st_main_flight_option==ST_PREF_COUNT) ||
       st_main_page==PAGE_MAP)
        return J_UP|J_DOWN|J_LEFT|J_RIGHT;
    if(st_main_page==PAGE_HUB || st_main_page==PAGE_MARKET || st_main_page==PAGE_AVERAGE ||
       st_main_page==PAGE_SERVICE || st_main_page==PAGE_SHIP || st_main_page==PAGE_SHIP_LIST || st_main_page==PAGE_SLOT_SELECT ||
       st_main_page==PAGE_CREW || st_main_page==PAGE_FLIGHT_OPTIONS || st_main_page==PAGE_QUEST_LOG || st_main_page==PAGE_TRACK ||
       (st_main_page==PAGE_ROSTER && !st_main_roster_confirm) || (st_main_page==PAGE_NEWS && st_main_game.news_paid))
        return J_UP|J_DOWN;
    return 0u;
}
/* Save-and-exit belongs to the live, landed career, not to a particular
 * menu. Explicit page allowlist prevents stale game data on the title,
 * setup, rankings or result screens from arming the gesture. */
static uint8_t port_exit_allowed(void){
    if(st_main_saved_game_status!=ST_SAVE_ACTIVE || st_main_arrival_frames || st_main_enc_auto ||
       st_main_game.encounter.active || st_main_game.encounter.arrival_pending || st_main_game.game_over)
        return 0u;
    switch(st_main_page){
    case PAGE_HUB:case PAGE_MARKET:case PAGE_TRADE:
    case PAGE_MAP:case PAGE_WARP:case PAGE_AVERAGE:
    case PAGE_SHIP:case PAGE_SHIP_LIST:case PAGE_SHIP_CONFIRM:
    case PAGE_GEAR_LIST:case PAGE_GEAR_CONFIRM:case PAGE_GEAR_SELL:case PAGE_GEAR_SELL_CONFIRM:
    case PAGE_BANK:case PAGE_BANK_AMOUNT:case PAGE_COVERAGE:
    case PAGE_CAREER:case PAGE_RETIRE:case PAGE_STATS:case PAGE_LIFETIME:
    case PAGE_PORT_REPORT:case PAGE_CREW:case PAGE_SPECIAL:
    case PAGE_QUEST_LOG:case PAGE_NEWS:case PAGE_ROSTER:case PAGE_TRACK:
    case PAGE_FLIGHT_OPTIONS:case PAGE_EQUIPMENT_OVERVIEW:
    case PAGE_SERVICE:case PAGE_SERVICE_TIP:
#ifdef ST_ACHIEVEMENT_REVIEW
    case PAGE_FRONTIER:case PAGE_LEGACY:
#endif
        return 1u;
    case PAGE_FLIGHT_HELP:
        return help_return!=PAGE_TITLE && !st_practice_active();
    default:return 0u;
    }
}
#ifdef ST_ACHIEVEMENT_REVIEW
static void pod_frame(uint8_t hit){
    uint8_t update=st_pod_poll(hit);
    if(update){
        if(update==ST_POD_SAVE && !save_active())mark_dirty();
        draw();
        ui_input.last_keys=joypad();st_ui_disarm(&ui_input);
    }
}
#endif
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
    st_main_saved_game_status=st_sram_load_status_scores(&st_main_scores);
#ifdef ST_UI_FONT_PREVIEW
    st_load_ui_font();
#endif
    draw();
    st_audio_play(ST_AUDIO_TITLE);
    while(1){
        uint8_t keys,hit,port_start,market_select=ST_PORT_START_PASS,training=0u;
#if defined(ST_LOCAL_CACHE_ENABLED) && defined(ST_LOCAL_PRECACHE_PREVIEW)
        uint8_t arrival_before=st_main_arrival_frames,save_due;
#endif
        wait_vbl_done();
        st_audio_tick();
        ++ticks;
        keys=joypad();
#ifdef ST_ACHIEVEMENT_REVIEW
        /* Restore the HUD before input changes pages; use normal dirty-save timer. */
        if(st_main_page==PAGE_HUB && st_ach_live_notice_gb(&st_main_game,(uint8_t)(!keys && !st_main_arrival_frames && !pending_save && st_main_saved_game_status==ST_SAVE_ACTIVE)))mark_dirty();
        if(st_main_page==PAGE_ENDING && !st_main_final_frames && st_main_saved_game_status==ST_SAVE_RESULT)
            st_ach_result_notice_gb(&st_main_game,keys);
#endif
        hit=st_ui_input(&ui_input,keys,repeat_mask());
        /* Clear only the landed receipt. The same input still moves the
         * cursor, opens a shortcut or starts the normal save gesture. */
        if(st_hub_notice_frames && st_main_page==PAGE_HUB && !st_main_arrival_frames &&
           (hit || !--st_hub_notice_frames)){
            st_main_enc_feedback=ST_ENC_OUTCOME_ADVANCED;
            st_clear_hub_notice();
        }
        port_start=ST_PORT_START_PASS;
        if(market_select_held || (!port_start_held && (hit&J_SELECT) && st_main_page==PAGE_MARKET && st_main_tab_sell))
            market_select=st_ui_market_select(&market_select_held,keys,hit,
                st_main_page==PAGE_MARKET && st_main_tab_sell,J_SELECT);
        if(market_select==ST_PORT_START_PASS && (port_start_held || (hit&J_START)))
            port_start=st_ui_port_start(&port_start_held,keys,hit,port_exit_allowed(),J_START);
        if(market_select!=ST_PORT_START_PASS){
            if(market_select==ST_PORT_START_EXIT){
                st_main_market_profit^=1u;st_audio_play(ST_AUDIO_CONFIRM);draw();st_ui_disarm(&ui_input);
            }else if(market_select==ST_PORT_START_TAP){press(J_SELECT);st_ui_disarm(&ui_input);}
        }else if(port_start!=ST_PORT_START_PASS){
            /* Consume the entire gesture before dispatch, including a
             * START held through the title transition. No duplicate save. */
            if(port_start==ST_PORT_START_EXIT){
                /* Keep the exact page and its unconfirmed selections on failure. */
                if(manual_save()){
                    if(st_main_page==PAGE_MAP && st_main_map_local)st_hide_local_chart();
                    st_main_page=PAGE_TITLE;draw();
                }
                st_ui_disarm(&ui_input);
            }else if(port_start==ST_PORT_START_TAP){
                if(st_main_page==PAGE_HUB){
                    manual_save(); /* no unnecessary redraw */
                }else press(J_START); /* preserve the original context action */
                st_ui_disarm(&ui_input);
            }
        }else if(st_main_page==PAGE_ENDING && st_main_final_frames){
            if(!--st_main_final_frames || (hit&(J_A|J_B|J_START))){
                st_main_final_frames=0u;
                draw();
                st_ui_disarm(&ui_input);
            }
        }else if(st_main_arrival_frames){
            --st_main_arrival_frames;
            if(!st_main_arrival_frames || (hit & (J_A|J_B))){
                st_main_arrival_frames=0;
                st_audio_play(arrival_cue(st_main_page==PAGE_ENCOUNTER?ST_AUDIO_CONTACT:ST_AUDIO_LAND));
                draw();
            }
        }
#ifdef ST_MOON_FINALE_PREVIEW
        else if(st_main_page==PAGE_MOON_FINALE){
            if(st_moon_finale_poll(hit)){
                st_main_page=PAGE_ENDING;draw();
                ui_input.last_keys=joypad();st_ui_disarm(&ui_input);
            }
        }
#endif
#ifdef ST_ACHIEVEMENT_REVIEW
        else if(st_main_page==PAGE_POD){
            pod_frame(hit);
        }
#endif
        else if(st_main_page==PAGE_ENCOUNTER && st_main_enc_auto){
            uint8_t decision=st_auto_poll(&st_main_game,st_main_enc_auto,keys,hit,&st_main_enc_feedback);
            if(decision==ST_AUTO_STOP){
                st_main_enc_auto=0u;draw();
                ui_input.last_keys=joypad();st_ui_disarm(&ui_input);
            }else if(decision==ST_AUTO_REVEAL){
                accept_encounter_action(st_main_enc_auto);
                if(st_main_enc_auto){
                    st_main_drawn_encounter_round=st_main_game.encounter.session.rounds;
                    st_cinematic_round(st_main_enc_last_action);
                    st_auto_begin(&st_main_game);
                }else draw();
                st_ui_disarm(&ui_input);
            }
        }else if(st_main_page==PAGE_FLIGHT_HELP && (training=st_practice_poll(keys,hit))){
            if(training==2u){
#ifdef ST_ACHIEVEMENT_REVIEW
                if(st_first_flight)st_finish_intro();
#endif
                draw();ui_input.last_keys=joypad();st_ui_disarm(&ui_input);
            }
        }else if(hit){
            uint8_t previous_page=st_main_page;
            press(hit);
            if(st_main_page!=previous_page || st_main_arrival_frames)st_ui_disarm(&ui_input);
        }
        /* The live buffer is private while automation is pending. */
#if defined(ST_LOCAL_CACHE_ENABLED) && defined(ST_LOCAL_PRECACHE_PREVIEW)
        save_due=(uint8_t)(pending_save==1u);
#endif
        if(!st_main_enc_auto && !training)idle_autosave(keys);
        st_cinematic_tick(keys);
        if(st_main_page==PAGE_HUB && !st_main_arrival_frames)st_dock_fire_tick();
#if defined(ST_LOCAL_CACHE_ENABLED) && defined(ST_LOCAL_PRECACHE_PREVIEW)
        /* Input, music, actual save publication and combat win priority.
         * The dirty-save countdown itself is not work; useful idle ticks
         * in those five seconds are available for the chart. */
        if(!keys && !hit && !training && !save_due && port_start==ST_PORT_START_PASS && market_select==ST_PORT_START_PASS){
            if(st_main_arrival_frames){
                /* Only a committed, fully resolved arrival; no encounter,
                 * auto-service pending, or late animation frame. */
                if(st_main_page==PAGE_HUB && st_main_saved_game_status==ST_SAVE_ACTIVE &&
                   !st_main_enc_auto && !pending_save && !st_main_game.encounter.active &&
                   !st_main_game.encounter.arrival_pending && !st_main_game.game_over)
                    st_local_precache_tick(&st_main_game,st_main_tracked_world,1u);
            }else if(!arrival_before && port_exit_allowed() &&
                     (st_main_page!=PAGE_MAP || !st_main_map_local) &&
                     (st_main_page!=PAGE_TRADE || st_main_dumping<2u))
                st_local_precache_tick(&st_main_game,st_main_tracked_world,0u);
        }
#endif
    }
}
