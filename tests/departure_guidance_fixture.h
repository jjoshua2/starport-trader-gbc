/* Generated normal-play departure boundaries and current-codec observations.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_DEPARTURE_GUIDANCE_FIXTURE_H
#define ST_TEST_DEPARTURE_GUIDANCE_FIXTURE_H
#include "initial_save_fixture.h"
#include "map_projection.h"
#include "crew.h"
#include "mercenary.h"
#include "recovery.h"

static uint8_t st_test_departure_nearest(const STGame *g){
    uint8_t i,best=255u;
    for(i=0u;i<ST_SYSTEMS;i++)if(i!=g->current){
        uint8_t d=st_travel_distance(&g->galaxy.systems[g->current],&g->galaxy.systems[i]);
        if(d<best)best=d;
    }
    return best;
}
static uint8_t st_test_departure_routes(const STGame *g){
    uint8_t i,n=0u;
    for(i=0u;i<ST_SYSTEMS;i++)n+=st_map_is_reachable(g,i);
    return n;
}
static int st_test_departure_quiet(STGame *g){
    STGame trial=*g;
    uint8_t target=st_map_next_target(g,g->current,1u);
    return target!=g->current && st_game_travel(&trial,target)==ST_TRADE_OK &&
        !trial.encounter.active && !trial.game_over;
}
static int st_test_departure_setup(STGame *g,const char *kind){
    uint32_t seed;
    uint8_t home;
    if(!strcmp(kind,"service")){
        if(!st_game_new(g,83837UL,2u))return 0;
        g->credits=25u;g->fuel=9u;g->hull=80u;
        return 1;
    }
    for(seed=1u;seed<256u;seed++){
        STGame trial;
        if(!st_game_new(g,seed,2u))return 0;
        if(!strcmp(kind,"stranded")){
            /* An ordinary economic loss boundary, not an invented isolated
             * galaxy: buy the real Flea, then save its depleted tank with
             * no cargo/gear/cash and the existing minimum loan exhausted. */
            if(st_game_purchase_ship_selected(g,0u,0u)!=ST_TRADE_OK)continue;
            g->credits=0u;g->debt=1000u;g->fuel=0u;
            if(st_test_departure_routes(g) || st_game_available_loan(g))continue;
            return 1;
        }else if(!strcmp(kind,"low-fuel") || !strcmp(kind,"low-fuel-bank")){
            uint8_t market=(uint8_t)!strcmp(kind,"low-fuel");
            if(market && (!g->sell_price[ST_GOOD_WATER] || !g->buy_price[ST_GOOD_WATER] ||
               !g->galaxy.systems[g->current].stock[ST_GOOD_WATER] ||
               st_game_buy(g,ST_GOOD_WATER,1u)!=ST_TRADE_OK))continue;
            g->credits=0u;g->fuel=0u;
            if(st_test_departure_routes(g))continue;
            trial=*g;
            if(market){if(st_game_sell(&trial,ST_GOOD_WATER,1u)!=ST_TRADE_OK)continue;}
            else if(st_game_borrow(&trial,500u)!=500u)continue;
            if(!st_game_service_apply(&trial,ST_SERVICE_BOTH) || !st_test_departure_quiet(&trial))continue;
            return 1;
        }else if(!strcmp(kind,"fees")){
            for(home=0u;home<ST_SYSTEMS;home++)if(g->galaxy.systems[home].market.tech==7u)break;
            if(home>=ST_SYSTEMS)continue;
            g->current=home;g->credits=200000UL;st_game_quotes(g);
            if(st_game_purchase_ship(g,4u)!=ST_TRADE_OK || st_recovery_buy_pod(g)!=ST_TRADE_OK ||
               st_recovery_toggle_insurance(g)!=ST_TRADE_OK)continue;
            g->current=g->mercenaries.home[0];st_game_quotes(g);
            if(st_mercenary_hire(g,1u)!=ST_TRADE_OK)continue;
            g->current=g->galaxy.wormholes[0];g->fuel=0u;
            st_game_mark_visited(g,g->current);st_game_quotes(g);
            g->credits=st_game_next_service_cost(g)+(uint32_t)25u*st_game_fuel_cost(g)-1u;
            g->preferences|=ST_PREF_RESERVE;
            trial=*g;
            if(st_game_borrow(&trial,500u)!=500u ||
               st_game_travel(&trial,trial.galaxy.wormholes[1])!=ST_TRADE_OK ||
               trial.encounter.active || trial.game_over)continue;
            return 1;
        }else if(!strcmp(kind,"debt")){
            g->credits=20000u;g->debt=100501UL;
            trial=*g;
            if(st_game_repay(&trial,1000u)!=1000u || !st_test_departure_quiet(&trial))continue;
            return 1;
        }else return 0;
    }
    return 0;
}
static int st_test_departure_state(const STGame *g){
    uint8_t i,first=1u;
    printf("{\"game_bytes\":%u,\"current\":%u,\"world\":\"%s\",\"credits\":%lu,\"debt\":%lu,"
           "\"fuel\":%u,\"capacity\":%u,\"hull\":%u,\"hull_max\":%u,\"ship\":%u,"
           "\"days\":%u,\"loan\":%lu,\"spendable\":%lu,\"wages\":%u,\"premium\":%lu,"
           "\"fees_paid\":%lu,\"no_claim\":%u,\"water\":%u,\"water_sell\":%u,"
           "\"nearest\":%u,\"encounter\":%u,\"next\":%u,\"routes\":[",
        (unsigned)sizeof(*g),(unsigned)g->current,st_system_names[g->current],
        (unsigned long)g->credits,(unsigned long)g->debt,(unsigned)g->fuel,(unsigned)st_game_fuel_tanks(g),
        (unsigned)g->hull,(unsigned)st_game_hull_max(g),(unsigned)g->ship_type,(unsigned)g->days,
        (unsigned long)st_game_available_loan(g),(unsigned long)st_game_spendable(g),(unsigned)st_crew_wages(g),
        (unsigned long)st_recovery_premium(g),(unsigned long)g->services.fees_paid,(unsigned)g->services.no_claim,
        (unsigned)g->cargo[ST_GOOD_WATER],(unsigned)g->sell_price[ST_GOOD_WATER],
        (unsigned)st_test_departure_nearest(g),(unsigned)g->encounter.active,
        (unsigned)st_map_next_target(g,g->current,1u));
    for(i=0u;i<ST_SYSTEMS;i++)if(st_map_is_reachable(g,i)){
        STVoyagePreview p;
        st_map_voyage_preview(g,i,0u,&p);
        printf("%s{\"id\":%u,\"name\":\"%s\",\"distance\":%u,\"wormhole\":%u,"
               "\"status\":%u,\"required_cash\":%lu,\"cash_paid\":%lu,\"debt_added\":%lu}",
            first?"":",",(unsigned)i,st_system_names[i],
            (unsigned)st_travel_distance(&g->galaxy.systems[g->current],&g->galaxy.systems[i]),
            (unsigned)st_is_wormhole_route(&g->galaxy,g->current,i),(unsigned)p.status,
            (unsigned long)p.required_cash,(unsigned long)p.cash_paid,(unsigned long)p.debt_added);
        first=0u;
    }
    puts("]}");return 0;
}
static int st_test_departure_command(int argc,char **argv){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0},bank,i;
    STGame g,restored;
    STHighScores scores;
    const char *kind;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    STAchievementState achievement={0};
#endif
    if(argc!=2 || strncmp(argv[1],"--departure-",12u))return -1;
    kind=argv[1]+12u;
    if(!strcmp(kind,"game")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram) || !st_save_load_slots(&g,ram))return 1;
        return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
    }
    if(!strcmp(kind,"state") || !strncmp(kind,"apply-",6u)){
        if(fread(&g,1,sizeof(g),stdin)!=sizeof(g))return 1;
        if(!strcmp(kind,"state"))return st_test_departure_state(&g);
        kind+=6u;
        if(!strcmp(kind,"both")){if(!st_game_service_apply(&g,ST_SERVICE_BOTH))return 1;}
        else if(!strcmp(kind,"repair")){if(!st_game_service_apply(&g,ST_SERVICE_REPAIR))return 1;}
        else if(!strcmp(kind,"borrow")){if(st_game_borrow(&g,500u)!=500u)return 1;}
        /* The actual shortcut repays up to500, including a final payment
         * or the last available credits. Keep the entire backend result. */
        else if(!strcmp(kind,"repay")){if(!st_game_repay(&g,500u))return 1;}
        else if(!strcmp(kind,"sell")){if(st_game_sell(&g,ST_GOOD_WATER,1u)!=ST_TRADE_OK)return 1;}
        else if(!strcmp(kind,"flea")){if(st_game_purchase_ship_selected(&g,0u,0u)!=ST_TRADE_OK)return 1;}
        else return 1;
        return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
    }
    for(bank=0u;bank<ST_SAVE_RAM_BANKS;bank++){
        memset(ram,0,sizeof(ram));st_scores_clear(&scores);
        if(bank){if(!st_game_new(&g,83837UL+bank,2u))return 1;g.credits=2000UL+bank;}
        else if(!st_test_departure_setup(&g,kind))return 1;
        if(!st_career_copy_name(g.commander_name,bank?"FAMILY CAPTAIN":"DEPARTURE TEST"))return 1;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        memset(&achievement,0,sizeof(achievement));
        if(!st_ach_capture_start(&achievement,&g,20u))return 1;
        if(!bank && !strcmp(kind,"fees"))st_ach_ship(&achievement,g.ship_type);
        st_ach_observe(&achievement,&g);
        memcpy(achievement.acknowledged,achievement.profile,ST_ACH_MASK_BYTES);
#endif
        for(i=0u;i<2u;i++){
#ifdef ST_ACHIEVEMENT_SAVE_LAB
            if(!st_save_store_achievement_slots(ram,&g,&scores,&achievement))return 1;
#else
            if(!st_save_store_profile_slots(ram,&g,&scores))return 1;
#endif
        }
        if(!st_save_load_slots(&restored,ram) || memcmp(&g,&restored,sizeof(g)))return 1;
        if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
    }
    return 0;
}
#endif
