/* First flight, family slots and landed shortcuts. GPL-2.0-or-later */
#pragma bank 78
#include <gb/gb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "pilot_ui.h"
#include "pod_ui.h"
#include "flight_loop.h"
#include "sram_gb.h"
#include "frontier_ui.h"
#include "port_ui.h"
#include "flight_practice.h"
#include "achievement_controller.h"
#include "campaign.h"
#include "cargo_quests.h"
#include "encounter_game.h"
#include "audio.h"

uint8_t st_first_flight,st_offer_return,st_market_from_route;
static uint8_t offered_slots;

/* A new pilot can skip straight to the editor. Never write an opt-out to
 * SRAM. An existing career or the slot's Flight School token skips the
 * automatic introduction, while the regular guide stays replayable. */
void st_begin_commander(void) ST_MAIN_BANKED {
    uint8_t bit;
    if(st_choose_career())return;
    st_refresh_setup_limits();
    st_main_page=PAGE_SETUP;
    if(st_main_saved_game_status)return;
    bit=(uint8_t)(1u<<st_sram_selected_slot());
    if((offered_slots&bit) || st_sram_has_training())return;
    offered_slots|=bit;
    st_flight_help_begin(0u);
    st_first_flight=1u;
    st_practice_begin();
    st_main_page=PAGE_FLIGHT_HELP;
}
void st_finish_intro(void) ST_MAIN_BANKED {
    if(st_first_flight && !st_practice_active()){
        st_first_flight=0u;
        st_main_page=PAGE_SETUP;
    }
}

/* Cursor movement and B are read-only. A is the sole commit point. */
uint8_t st_select_captain(void) ST_MAIN_BANKED {
    if(st_main_slot_cursor==st_sram_selected_slot())return 0u;
    if(!st_sram_select_slot(st_main_slot_cursor))return 0u;
    st_main_saved_game_status=st_sram_load_status_scores(&st_main_scores);
    st_main_resume_failed=0u;
    st_main_setup_difficulty=2u;
    st_main_setup_name[0]=0;
    st_setup_next_captain();
    st_refresh_setup_limits();
    return 1u;
}

/* Only the transition from flight to a real landing can surface a new
 * mission. No rerolls, event acceptance, or popup on ordinary dock draws.
 * Show the same illustrated offer as Port Report, with a direct way back. */
uint8_t st_arrival_page(void) ST_MAIN_BANKED {
    uint8_t event;
    if(st_main_game.encounter.active)return PAGE_ENCOUNTER;
    if(st_main_game.encounter.arrival_pending || st_main_game.game_over)return PAGE_HUB;
    st_loop_land();
    if(st_main_enc_feedback==ST_ENC_OUTCOME_RESCUED ||
       st_main_game.cargo_quests.notice==ST_CARGO_NOTICE_MELTDOWN)
        return st_pod_landing(1u);
    event=st_campaign_event(&st_main_game);
    switch(event){
    case ST_EVENT_MEDICINE_PICKUP: case ST_EVENT_ARTIFACT_PICKUP:
    case ST_EVENT_JAREK_PICKUP: case ST_EVENT_WILD_PICKUP:
    case ST_EVENT_REACTOR_PICKUP: case ST_EVENT_INVASION_WARNING:
    case ST_EVENT_MONSTER_OFFER: case ST_EVENT_DRAGONFLY_OFFER:
    case ST_EVENT_SCARAB_OFFER: case ST_EVENT_EXPERIMENT_OFFER:
    case ST_EVENT_TRIBBLE_BUY:
    case ST_EVENT_MEDICINE_DELIVERY: case ST_EVENT_ARTIFACT_DELIVERY:
    case ST_EVENT_JAREK_DELIVERY: case ST_EVENT_INVASION_RESCUED:
    case ST_EVENT_WILD_DELIVERY: case ST_EVENT_REACTOR_DELIVER:
    case ST_EVENT_MONSTER_REWARD: case ST_EVENT_DRAGONFLY_CLUE:
    case ST_EVENT_DRAGONFLY_REWARD: case ST_EVENT_SCARAB_DESTROYED:
    case ST_EVENT_EXPERIMENT_STOP: case ST_EVENT_TRIBBLE_SELL:
    case ST_EVENT_COMPACTOR: case ST_EVENT_MORGAN_LASER:
    case ST_EVENT_LIGHTNING_SHIELD: case ST_EVENT_HULL_UPGRADE:
        if(st_campaign_accept_status(&st_main_game,event)==ST_TRADE_OK){
            st_offer_return=PAGE_HUB;
            st_main_campaign_feedback=255u;
            return PAGE_SPECIAL;
        }
        break;
    }
    if(st_main_game.cargo_quests.notice || st_main_enc_feedback==ST_ENC_OUTCOME_ARRESTED)
        return PAGE_HUB;
    return st_pod_landing(0u);
}

/* The outer view owns Back. Average Prices never authorizes a purchase
 * or changes the ship's location. Buy always uses the current port's
 * ordinary stock, disclosure, quantity and confirmation checks. */
uint8_t st_price_shortcut(uint8_t key) ST_MAIN_BANKED {
    if(st_main_page==PAGE_AVERAGE){
        if(key==J_SELECT || (key==J_B && !st_market_from_route)){
            st_main_tab_sell=0u;
            st_main_page=PAGE_MARKET;
            return 1u;
        }
    }else if(st_main_page==PAGE_MARKET && !st_main_market_profit){
        if(key==J_SELECT && !st_main_tab_sell){
            if(!st_market_from_route){
                st_main_jump_mode=0u;
                st_loop_route();
                if(st_main_target==st_main_game.current){
                    gotoxy(0u,15u);printf("No worlds in range  ");
                    st_audio_play(ST_AUDIO_DENIED);
                    return 2u;
                }
            }
        }else if(key!=J_B || !st_market_from_route)return 0u;
        st_main_average_difference=(uint8_t)((st_main_game.preferences&ST_PREF_PRICE_DIFF)!=0u);
        st_main_page=PAGE_AVERAGE;
        return 1u;
    }
    return 0u;
}
