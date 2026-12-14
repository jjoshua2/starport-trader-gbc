/* Shared ordinary/integrated interface boundaries, through current codecs.
 * Initial market/credit boundaries are fixtures; every tested interaction
 * happens through the cartridge controller. Quest offers use real acceptance.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_COMMERCE_OBJECTIVES_FIXTURE_H
#define ST_TEST_COMMERCE_OBJECTIVES_FIXTURE_H
#include "initial_save_fixture.h"
#include "campaign.h"
#include "map_projection.h"

static int st_test_commerce_setup(STGame *g,const char *kind){
    uint8_t i,world;
    uint32_t seed;
    if(!st_game_new(g,83837UL,2u))return 0;
    if(!strcmp(kind,"bank-open") || !strcmp(kind,"empty"))return 1;
    if(!strcmp(kind,"bank-no-cash")){g->credits=49u;g->debt=100u;return 1;}
    if(!strcmp(kind,"bank-cap")){g->credits=ST_MAX_CREDITS;return 1;}
    if(!strcmp(kind,"market")){
        static const uint8_t owned[ST_GOODS]={2,2,2,2,1,1,1,1,0,1};
        static const uint16_t basis[ST_GOODS]={180,250,199,201,0,100,60,120,0,100};
        g->credits=50000UL;g->debt=100u;
        g->galaxy.systems[g->current].market.status=0u;
        for(i=0u;i<ST_GOODS;i++){
            g->buy_price[i]=g->sell_price[i]=i==ST_GOOD_ROBOTS?0u:100u;
            g->cargo[i]=owned[i];g->cost_basis[i]=basis[i];
        }
        return st_game_hold(g)==13u;
    }
    if(!strcmp(kind,"market-event")){
        g->galaxy.systems[g->current].market.status=ST_STATUS_CROP_FAILURE;
        g->galaxy.systems[g->current].stock[ST_GOOD_WATER]=20u;
        g->galaxy.systems[g->current].stock[ST_GOOD_FOOD]=3u;
        g->buy_price[ST_GOOD_WATER]=2u;g->sell_price[ST_GOOD_WATER]=1u;
        g->buy_price[ST_GOOD_FOOD]=301u;g->sell_price[ST_GOOD_FOOD]=300u;
        return 1;
    }
    if(!strcmp(kind,"undisclosed") || !strcmp(kind,"revealed")){
        uint8_t artifact=(uint8_t)!strcmp(kind,"undisclosed");
        uint8_t event=artifact?ST_EVENT_ARTIFACT_PICKUP:ST_EVENT_MEDICINE_PICKUP;
        for(seed=1u;seed<=128u;seed++){
            if(!st_game_new(g,seed,2u))continue;
            g->credits=20000UL;
            for(world=0u;world<ST_SYSTEMS;world++){
                g->current=world;
                if(st_campaign_event(g)==event)break;
            }
            if(world==ST_SYSTEMS)continue;
            st_game_mark_visited(g,g->current);st_game_quotes(g);
            if(st_campaign_accept(g)!=ST_TRADE_OK)continue;
            return artifact?(g->campaign.artifact && !st_map_quest_targets(g,0)):
                (g->campaign.medicine==1u && st_map_quest_targets(g,0));
        }
    }
    return 0;
}

static int st_test_commerce_command(int argc,char **argv){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0},bank,i;
    STGame g,restored;
    STHighScores scores;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    STAchievementState achievement;
#endif
    if(argc!=2 || strncmp(argv[1],"--commerce-",11u))return -1;
    for(bank=0u;bank<ST_SAVE_RAM_BANKS;bank++){
        memset(ram,0,sizeof(ram));st_scores_clear(&scores);
        if(bank){if(!st_game_new(&g,83837UL+bank,2u))return 1;g.credits=2000UL+bank;}
        else if(!st_test_commerce_setup(&g,argv[1]+11u))return 1;
        if(!st_career_copy_name(g.commander_name,bank?"FAMILY CAPTAIN":"QUALITY TEST"))return 1;
        st_game_mark_visited(&g,g.current);
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        memset(&achievement,0,sizeof(achievement));
        if(!st_ach_capture_start(&achievement,&g,20u))return 1;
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
