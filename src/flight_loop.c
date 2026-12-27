/* Integrated flight controls. SPDX-License-Identifier: GPL-2.0-or-later */
#pragma bank 83
#include <gb/gb.h>
#include "flight_loop.h"
#include "loop_rules.h"
#include "pilot_ui.h"
#include "map_projection.h"
#include "achievement_live.h"
#include "trade_screen.h"
#include "campaign.h"
#include "service_quote.h"
#include "bank_rules.h"
#include "local_chart.h"
#include "audio.h"

static uint8_t previous_port,last_buy,short_visit,bank_back,service_back;
uint8_t st_quick_row,st_quick_choices,st_swap_slot;
void st_loop_reset(void) ST_MAIN_BANKED {
    previous_port=ST_SYSTEMS;last_buy=ST_GOODS;
    short_visit=bank_back=service_back=0u;
}
uint8_t st_loop_launch(void) ST_MAIN_BANKED {
    STGame *g=&st_main_game;
    uint8_t from=g->current,to=st_main_target,seen=st_game_visited(g,to);
    uint8_t result=st_ach_live_travel(g,to,st_main_jump_mode,st_main_warp_error==ST_TRAVEL_WILD_UNARMED);
    if(result==ST_TRADE_OK){
        previous_port=from;
        short_visit=seen && g->current==to && (g->career_extension[ST_LOOP_OPTIONS]&ST_LOOP_SHORT);
    }
    return result;
}
uint8_t st_loop_short_visit(void) ST_MAIN_BANKED {return short_visit;}

/* Keep a deliberate same-port selection, including one made in Prices.
 * On a new leg prefer the public quest route, then the return flight. */
void st_loop_route(void) ST_MAIN_BANKED {
    STGame *g=&st_main_game;
    uint8_t next;
    if(st_map_is_reachable(g,st_main_target))return;
    next=st_quest_hop(g,st_map_pinned_world(g));
    if(next>=ST_SYSTEMS)next=previous_port;
    st_main_target=st_map_is_reachable(g,next)?next:st_map_next_target(g,g->current,1u);
}

void st_loop_pin(uint8_t event) ST_MAIN_BANKED {
    uint8_t id;
    switch(event){
    case ST_EVENT_MOON_SALE:id=ST_QUEST_PIN_MOON;break;
    case ST_EVENT_MEDICINE_PICKUP:id=ST_QUEST_PIN_MEDICINE;break;
    case ST_EVENT_JAREK_PICKUP:id=ST_QUEST_PIN_JAREK;break;
    case ST_EVENT_INVASION_WARNING:id=ST_QUEST_PIN_INVASION;break;
    case ST_EVENT_WILD_PICKUP:id=ST_QUEST_PIN_WILD;break;
    case ST_EVENT_REACTOR_PICKUP:id=ST_QUEST_PIN_REACTOR;break;
    case ST_EVENT_MONSTER_OFFER:id=ST_QUEST_PIN_MONSTER;break;
    case ST_EVENT_DRAGONFLY_OFFER:case ST_EVENT_DRAGONFLY_CLUE:id=ST_QUEST_PIN_DRAGONFLY;break;
    case ST_EVENT_EXPERIMENT_OFFER:id=ST_QUEST_PIN_EXPERIMENT;break;
    default:
        /* Recheck the current pin before saving a completed objective.
         * Never reveal an undisclosed buyer, encounter or future clue. */
        id=st_main_game.career_extension[ST_QUEST_PIN_BYTE];
        if(!id)return;
        break;
    }
    st_main_game.career_extension[ST_QUEST_PIN_BYTE]=id;
    st_main_tracked_world=st_map_pinned_world(&st_main_game);
    if(st_main_tracked_world>=ST_SYSTEMS)st_main_game.career_extension[ST_QUEST_PIN_BYTE]=0u;
    st_main_target=st_main_game.current;
}

/* Prefer an actionable row. Keep refused cargo visible when that is all
 * that remains. A partial sale keeps the current good under the cursor. */
static void select_cargo(uint8_t first){
    uint8_t n,good=first,held=ST_GOODS;
    for(n=0;n<ST_GOODS;n++){
        if(st_main_game.cargo[good]){
            if(held==ST_GOODS)held=good;
            if(st_main_game.sell_price[good]){held=good;break;}
        }
        if(++good==ST_GOODS)good=0;
    }
    st_main_tab_sell=held<ST_GOODS;
    st_main_good=st_main_tab_sell?held:last_buy<ST_GOODS?last_buy:0u;
    if(!st_main_tab_sell)st_main_market_profit=0u;
}
void st_loop_land(void) ST_MAIN_BANKED {
    select_cargo(0u);
    st_main_target=st_main_game.current;
}
uint8_t st_loop_trade_done(void) ST_MAIN_BANKED {
    if(!st_main_dumping && !st_main_tab_sell){last_buy=st_main_good;return 0u;}
    select_cargo(st_main_good);
    return !st_main_dumping;
}
static uint8_t bank(uint8_t origin){
    bank_back=origin;st_main_bank_feedback=0u;st_main_page=PAGE_BANK;
    return LOOP_DRAW;
}
static uint8_t quick_key(uint8_t key){
    STGame *g=&st_main_game;
    if(key==J_B){st_main_page=PAGE_FLIGHT_OPTIONS;return LOOP_DRAW;}
    if(key==J_UP || key==J_DOWN){
        st_quick_row=key==J_DOWN?(st_quick_row==2u?0u:st_quick_row+1u):
            (st_quick_row?st_quick_row-1u:2u);
    }else if(key==J_A){
        if(st_quick_row){
            st_quick_choices^=st_quick_row==1u?ST_LOOP_SHORT:ST_LOOP_SINGLE;
            g->career_extension[ST_LOOP_OPTIONS]=st_quick_choices;
        }else{
            g->preferences|=ST_PREF_AUTO_FUEL|ST_PREF_AUTO_REPAIR|ST_PREF_CONTINUOUS|
                ST_PREF_IGNORE_POLICE|ST_PREF_IGNORE_PIRATES|ST_PREF_IGNORE_TRADERS;
            st_game_combat_preset(g,1u);
            st_service_tip_answer(g,ST_SERVICE_FUEL,1u);
            st_service_tip_answer(g,ST_SERVICE_REPAIR,1u);
            g->career_extension[ST_LOOP_OPTIONS]=ST_LOOP_SHORT;
            st_main_page=PAGE_FLIGHT_OPTIONS;
        }
        st_audio_play(ST_AUDIO_CONFIRM);return LOOP_COMMIT;
    }else return LOOP_HANDLED;
    return LOOP_DRAW;
}
/* Manual Manage remains available. Only cycle fitted items the yard can
 * take in exchange for a different item of the requested category. */
uint8_t st_swap_next(uint8_t start,uint8_t forward) ST_MAIN_BANKED {
    uint8_t i,cat=st_main_gear_category,slot=start;
    STGame *g=&st_main_game;
    const int8_t *slots=cat==ST_EQUIP_WEAPON?g->weapon:cat==ST_EQUIP_SHIELD?g->shield:g->gadget;
    uint32_t refund;
    for(i=0u;i<ST_SLOTS;i++){
        if(forward)slot=slot+1u>=ST_SLOTS?0u:slot+1u;
        else slot=slot?slot-1u:ST_SLOTS-1u;
        if(slots[slot]!=ST_SHOP_ITEM(cat,st_main_gear_item) &&
           st_game_equipment_sell_quote(g,cat,slot,&refund)==ST_TRADE_OK)return slot;
    }
    return ST_SLOTS;
}
static uint8_t swap_key(uint8_t key){
    uint8_t cat=st_main_gear_category;
    STSwapQuote quote;
    if(key==J_B)st_main_page=PAGE_GEAR_LIST;
    else if(key==J_UP || key==J_DOWN)st_swap_slot=st_swap_next(st_swap_slot,key==J_DOWN);
    else if(key==J_A){
        uint8_t ok=st_exchange(&st_main_game,cat,st_swap_slot,ST_SHOP_ITEM(cat,st_main_gear_item),&quote,1u);
        st_audio_result(ST_AUDIO_EQUIP,ok==ST_TRADE_OK);
        if(ok!=ST_TRADE_OK)return LOOP_HANDLED;
        st_main_ship_feedback=ok;st_main_page=PAGE_GEAR_LIST;
        return LOOP_COMMIT;
    }else return LOOP_HANDLED;
    return LOOP_DRAW;
}
static uint8_t market_key(uint8_t key){
    uint8_t status;
    if(key==J_START && st_main_tab_sell && !st_main_market_profit){
        STBulkQuote quote;
        st_bulk_quote(&st_main_game,&quote);
        if(!quote.stacks){st_audio_play(ST_AUDIO_DENIED);return LOOP_HANDLED;}
        st_main_page=PAGE_SELL_ALL;return LOOP_DRAW;
    }
    if(key!=J_A || st_main_tab_sell)return LOOP_PASS;
    status=st_trade_screen_status(&st_main_game,st_main_good,0u);
    if(status==ST_MARKET_DEBT)return bank(PAGE_MARKET);
    if(status==ST_MARKET_FULL){
        select_cargo(0u);
        if(st_main_tab_sell)return LOOP_DRAW;
    }
    return LOOP_PASS;
}
uint8_t st_loop_key(uint8_t key) ST_MAIN_BANKED {
    STGame *g=&st_main_game;
    switch(st_main_page){
    case PAGE_HUB:
        bank_back=service_back=0u;break;
    case PAGE_QUICK:return quick_key(key);
    case PAGE_FLIGHT_OPTIONS:
        if(key==J_START){
            st_quick_row=0u;st_quick_choices=g->career_extension[ST_LOOP_OPTIONS];
            st_main_page=PAGE_QUICK;return LOOP_DRAW;
        }
        break;
    case PAGE_MARKET:return market_key(key);
    case PAGE_SELL_ALL:
        if(key==J_B){st_main_page=PAGE_MARKET;return LOOP_DRAW;}
        if(key==J_A && st_bulk_commit(g)){
            st_audio_play(ST_AUDIO_SELL);
            select_cargo(0u);st_main_page=PAGE_MARKET;return LOOP_COMMIT;
        }
        return LOOP_HANDLED;
    case PAGE_GEAR_LIST:
        if(key==J_START && st_game_equipment_buy_status(g,st_main_gear_category,
            ST_SHOP_ITEM(st_main_gear_category,st_main_gear_item))==ST_TRADE_NO_SLOT){
            st_swap_slot=st_swap_next(ST_SLOTS-1u,1u);
            if(st_swap_slot>=ST_SLOTS){st_audio_play(ST_AUDIO_DENIED);return LOOP_HANDLED;}
            st_main_page=PAGE_SWAP;return LOOP_DRAW;
        }
        break;
    case PAGE_SWAP:return swap_key(key);
    case PAGE_MAP:
        if(key==J_A && !st_main_jump_mode && !st_map_is_reachable(g,st_main_target) &&
           g->fuel<st_game_fuel_tanks(g)){
            if(st_main_map_local)st_hide_local_chart();
            st_main_service_choice=st_main_service_done=0u;
            service_back=1u;st_main_page=PAGE_SERVICE;return LOOP_DRAW;
        }
        break;
    case PAGE_SERVICE:
        if(key==J_B && service_back){
            service_back=0u;st_loop_route();st_main_page=PAGE_MAP;return LOOP_DRAW;
        }
        break;
    case PAGE_WARP:
        if(key==J_A && g->debt>ST_BANK_MAX_DEBT_FOR_TRAVEL)return bank(PAGE_WARP);
        break;
    case PAGE_BANK:
        if(key==J_B && bank_back){
            st_main_page=bank_back;bank_back=0u;st_main_warp_error=ST_TRADE_OK;
            return LOOP_DRAW;
        }
        break;
    }
    return LOOP_PASS;
}
