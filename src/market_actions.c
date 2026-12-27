/* Market and destination comparison controls.
 * Space Trader 1.2.2 Copyright (C) 2000-2005 Pieter Spronck.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef ST_ACHIEVEMENT_REVIEW
#pragma bank 83
#include "pilot_ui.h"
#include "loop_rules.h"
#include "achievement_controller.h"
#else
#pragma bank 5
#endif
#include <gb/gb.h>
#include <gb/cgb.h>
#include "main_screen.h"
#include "market_actions.h"
#include "trade_render.h"
#include "trade_screen.h"
#include "map_projection.h"
#include "galaxy_render.h"
#include "audio.h"

static void change_world(uint8_t forward){
#ifdef ST_ACHIEVEMENT_REVIEW
    st_main_target=st_ach_review_target(&st_main_game,st_main_jump_mode,st_main_target,forward);
#else
    if(!st_main_jump_mode)st_main_target=st_map_next_target(&st_main_game,st_main_target,forward);
    else do{
        if(forward)st_main_target=(st_main_target+1u)%ST_SYSTEMS;
        else st_main_target=st_main_target?st_main_target-1u:ST_SYSTEMS-1u;
    }while(st_main_target==st_main_game.current);
#endif
}
uint8_t st_market_key(uint8_t key) ST_MAIN_BANKED {
#ifdef ST_ACHIEVEMENT_REVIEW
    if(key==J_SELECT || key==J_B){
        uint8_t action=st_price_shortcut(key);
        if(action)return action==1u?MARKET_DRAW:MARKET_RENDERED;
    }
#endif
    if(st_main_page==PAGE_AVERAGE){
        if(key&J_B)st_main_page=PAGE_WARP;
        else if(key&(J_UP|J_DOWN)){
            uint8_t previous=st_main_target;
            change_world((key&J_UP)?0u:1u);
            if(st_main_target==previous)return MARKET_RENDERED;
            st_main_warp_error=ST_TRADE_OK;
#ifdef ST_ACHIEVEMENT_REVIEW
        }else if(key==J_A){
            st_main_warp_error=ST_TRADE_OK;st_main_page=PAGE_WARP;
#endif
        }else if(key&(J_A|J_LEFT|J_RIGHT)){
            st_main_average_difference^=1u;st_main_game.preferences^=ST_PREF_PRICE_DIFF;
            st_update_average_prices(&st_main_game,st_main_average_difference);
            return MARKET_CHANGED;
        }else return MARKET_RENDERED;
        return MARKET_DRAW;
    }
#ifdef ST_MARKET_TAB_UPDATE
    if(!st_main_market_profit && (key==J_LEFT || key==J_RIGHT ||
       (key==J_SELECT && !st_main_tab_sell)) &&
       !SCX_REG && !SCY_REG && !(LCDC_REG&0x28u) && !(VBK_REG&1u)){
        st_main_tab_sell^=1u;
        st_draw_market_prices(&st_main_game,st_main_good,st_main_tab_sell);
        return MARKET_RENDERED;
    }
#endif
    if(key & J_UP)st_main_good=st_main_good?st_main_good-1:ST_GOODS-1;
    if(key & J_DOWN)st_main_good=(uint8_t)((st_main_good+1u)%ST_GOODS);
    if(key & (J_LEFT|J_RIGHT)){st_main_tab_sell^=1u;st_main_market_profit=0u;}
    if(key & J_B){if(st_main_market_profit)st_main_market_profit=0u;else st_main_page=PAGE_HUB;}
    else if((key & J_SELECT) && st_main_tab_sell){
        if(st_game_dump_limit(&st_main_game,st_main_good)){st_main_dumping=1u;st_main_quantity=1u;st_main_page=PAGE_TRADE;}
        else{st_audio_play(ST_AUDIO_DENIED);if(key==J_SELECT)return MARKET_RENDERED;}
    }else if(key & J_SELECT)st_main_tab_sell=1u;
    else if(key & J_A){
        uint8_t limit;
        st_main_dumping=0u;limit=st_main_max_trade_quantity();
        if(!limit){st_audio_play(ST_AUDIO_DENIED);return MARKET_RENDERED;}
        st_main_quantity=1u;
#ifdef ST_ACHIEVEMENT_REVIEW
        if(st_main_tab_sell && !(st_main_game.career_extension[ST_LOOP_OPTIONS]&ST_LOOP_SINGLE))
            st_main_quantity=limit;
#endif
        st_main_page=PAGE_TRADE;
    }
    return MARKET_DRAW;
}
