/* Generated ports, real local quotes and a quiet two-leg flight.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_FLIGHT_LOOP_FIXTURE_H
#define ST_FLIGHT_LOOP_FIXTURE_H
#include "loop_rules.h"
#include "trade_screen.h"
static int st_test_loop_route(STGame *g,const char *kind){
    STGame h;
    uint32_t seed;
    uint8_t a,b;
    int delivery=!strcmp(kind,"loop-delivery"),gear=!strcmp(kind,"loop-gear");
    if(!strcmp(kind,"loop-loss") || !strcmp(kind,"loop-debt")){
        if(!st_game_new(g,1u,1u))return 0;
        for(a=0u;a<ST_SYSTEMS;a++){
            g->current=a;st_game_quotes(g);
            if(!g->sell_price[0] || g->sell_price[9])continue;
            if(!strcmp(kind,"loop-debt"))g->debt=100001UL;
            else{
                g->cargo[0]=2u;g->cost_basis[0]=500u;
                g->cargo[9]=1u;g->cost_basis[9]=4100u;
            }
            return 1;
        }
        return 0;
    }
    if(!delivery && !gear && strcmp(kind,"loop-trade"))return 0;
    for(seed=1u;seed<=2048u;seed++){
        if(!st_game_new(g,seed,1u))continue;
        g->credits=gear?18000UL:3000UL;
        if(!gear && !delivery)g->preferences|=ST_PREF_AUTO_FUEL|ST_PREF_IGNORE_TRADERS|ST_PREF_IGNORE_PIRATES;
        if(delivery){g->campaign.medicine=1u;g->career_extension[ST_QUEST_PIN_BYTE]=ST_QUEST_PIN_MEDICINE;}
        for(a=0u;a<ST_SYSTEMS;a++){
            g->current=a;
            if(gear){
                if(g->galaxy.systems[a].market.tech>=6u && g->weapon[0]==0)return 1;
                continue;
            }
            b=delivery?ST_EVENT_JAPORI:st_map_next_target(g,a,1u);
            if(!st_map_is_reachable(g,b))continue;
            h=*g;st_game_mark_visited(&h,a);st_game_quotes(&h);
            if(!delivery){
                if(st_game_average_price(&h,b,0u)<=h.buy_price[0] ||
                   st_game_average_price(&h,b,2u)<=h.buy_price[2] ||
                   st_trade_screen_max_quantity(&h,0u,0u)<6u || st_game_buy(&h,0u,6u)!=ST_TRADE_OK ||
                   st_trade_screen_max_quantity(&h,2u,0u)<9u || st_game_buy(&h,2u,9u)!=ST_TRADE_OK)continue;
            }
            if(st_game_travel(&h,b)!=ST_TRADE_OK || h.encounter.active || h.current!=b)continue;
            if(delivery){
                if(st_campaign_event(&h)==ST_EVENT_MEDICINE_DELIVERY)return 1;
                continue;
            }
            if(st_campaign_event(&h) || !st_map_is_reachable(&h,a) ||
               st_map_next_target(&h,b,1u)==a || 6u*h.sell_price[0]<=h.cost_basis[0] ||
               9u*h.sell_price[2]<=h.cost_basis[2])continue;
            st_game_sell(&h,0u,6u);st_game_sell(&h,2u,9u);
            if(h.credits<3140UL || st_game_travel(&h,a)!=ST_TRADE_OK ||
               h.encounter.active || h.current!=a || st_campaign_event(&h))continue;
            return 1;
        }
    }
    return 0;
}
#endif
