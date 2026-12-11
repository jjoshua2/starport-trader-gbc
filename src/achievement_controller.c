/* Same controller quote and navigation helpers, in an independent ROM bank.
 * GPL-2.0-or-later */
#ifdef __SDCC
#pragma bank 88
#endif
#include "achievement_controller.h"
#include "trade_screen.h"
#include "map_projection.h"
#include "scenario_rules.h"
#ifdef ST_ACHIEVEMENT_REVIEW
uint16_t st_game_port_buy_price(const STGame *g,uint8_t good) ST_GAME_BANKED {
    if(!g || good>=ST_GOODS || g->current>=ST_SYSTEMS)return 0u;
    return st_scenario_export(g->galaxy.scenario,g->galaxy.systems[g->current].x,good)?g->buy_price[good]:0u;
}
#endif
uint8_t st_ach_review_quantity(const STGame *g,uint8_t good,uint8_t enc_good,uint8_t dumping,uint8_t tab_sell) ST_GAME_BANKED {
    uint16_t n;
    if(!dumping)return st_trade_screen_max_quantity(g,good,tab_sell);
    n=dumping==1u ? st_game_dump_limit(g,good) : dumping==3u ? st_game_encounter_plunder_limit(g,enc_good) :
        dumping>=4u ? st_game_encounter_trade_limit(g,dumping==4u?ST_ENC_ACTION_BUY:ST_ENC_ACTION_SELL,enc_good) : g->cargo[enc_good];
    return (uint8_t)(n>75u?75u:n);
}
uint16_t st_ach_review_price(const STGame *g,uint8_t good,uint8_t enc_good,uint8_t dumping,uint8_t tab_sell) ST_GAME_BANKED {
    uint8_t selected=dumping>=2u?enc_good:good;
    return dumping==1u ? 5u*(g->difficulty+1u) :
           dumping>=4u ? st_game_encounter_quote(g,dumping==4u?ST_ENC_ACTION_BUY:ST_ENC_ACTION_SELL,selected) :
           dumping>=2u ? 0u : tab_sell?g->sell_price[selected]:st_game_port_buy_price(g,selected);
}
uint8_t st_ach_review_route(const STGame *g,uint8_t jump_mode,uint8_t to) ST_GAME_BANKED {
    return jump_mode ? to<ST_SYSTEMS && to!=g->current : st_map_is_reachable(g,to);
}
uint8_t st_ach_review_target(const STGame *g,uint8_t jump_mode,uint8_t target,uint8_t direction) ST_GAME_BANKED {
    uint8_t n=0u,idx=target;
#ifndef ST_MAP_NAV_REFERENCE
    if(!jump_mode)return st_map_next_target(g,target,direction);
#endif
    while(n++<ST_SYSTEMS){
        if(direction){
#ifdef ST_MAP_NAV_REFERENCE
            idx=(uint8_t)((idx+1u)%ST_SYSTEMS);
#else
            if(++idx==ST_SYSTEMS)idx=0u;
#endif
        }else idx=idx==0u?ST_SYSTEMS-1u:idx-1u;
        if(st_ach_review_route(g,jump_mode,idx))return idx;
    }
    return target;
}
