/* Existing campaign offer recipes shared by both current save codecs.
 * No ROM-memory patches or event/planet changes in the controller test.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_CAMPAIGN_AVAILABILITY_FIXTURE_H
#define ST_TEST_CAMPAIGN_AVAILABILITY_FIXTURE_H
#include "campaign.h"
#include "cargo_quests.h"
#include "crew.h"
#include "career.h"
#include "save_codec.h"
#include <stdio.h>
#include <string.h>

static int st_test_campaign_availability_setup(STGame *g,const char *kind){
    uint8_t event,world,i,blocked;
    uint32_t seed;
    if(!st_game_new(g,83837UL,2u))return 0;
    if(!strcmp(kind,"jarek") || !strcmp(kind,"jarek-no-berth") || !strcmp(kind,"jarek-passenger")){
        /* Same generated Montor offer and hull purchase as --campaign-jarek. */
        g->current=g->campaign_extra.jarek_location;
        if(g->current>=ST_SYSTEMS)return 0;
        g->credits=200000UL;g->galaxy.systems[g->current].market.tech=7u;
        st_game_quotes(g);
        if(strcmp(kind,"jarek-no-berth") && st_game_purchase_ship(g,4u)!=ST_TRADE_OK)return 0;
        if(!strcmp(kind,"jarek-passenger")){
            g->wild.status=1u;g->wild.location=ST_EVENT_NO_LOCATION;
            if(st_game_buy_equipment(g,ST_EQUIP_WEAPON,1u)!=ST_TRADE_OK)return 0;
        }
        event=ST_EVENT_JAREK_PICKUP;
    }else if(!strcmp(kind,"wild") || !strcmp(kind,"wild-unarmed") ||
             !strcmp(kind,"wild-reactor") || !strcmp(kind,"wild-no-berth")){
        if(!st_game_new_commander(g,83837UL,2u,2u,3u,8u,7u))return 0;
        g->current=g->wild.location;
        if(g->current>=ST_SYSTEMS)return 0;
        g->credits=200000UL;g->galaxy.systems[g->current].market.tech=7u;
        st_game_quotes(g);
        if(st_game_purchase_ship(g,4u)!=ST_TRADE_OK)return 0;
        if(strcmp(kind,"wild-unarmed") && st_game_buy_equipment(g,ST_EQUIP_WEAPON,1u)!=ST_TRADE_OK)return 0;
        st_game_set_police_score(g,-6);
        if(!strcmp(kind,"wild-reactor")){
            g->cargo_quests.reactor=1u;
            g->cargo_quests.locations[ST_REACTOR_OFFER]=ST_EVENT_NO_LOCATION;
        }
        if(!strcmp(kind,"wild-no-berth")){
            g->campaign_extra.jarek=1u;g->campaign_extra.jarek_location=ST_EVENT_NO_LOCATION;
        }
        event=ST_EVENT_WILD_PICKUP;
    }else if(!strcmp(kind,"medicine-offer") || !strcmp(kind,"medicine-no-space")){
        /* Preserve the ordinary fixture's first naturally generated offer. */
        for(seed=1u;seed<=128u;seed++){
            if(!st_game_new(g,seed,2u))continue;
            for(world=0u;world<ST_SYSTEMS;world++){
                g->current=world;
                if(st_campaign_event(g)==ST_EVENT_MEDICINE_PICKUP)break;
            }
            if(world<ST_SYSTEMS)break;
        }
        if(seed>128u)return 0;
        if(!strcmp(kind,"medicine-no-space")){
            g->cargo[ST_GOOD_WATER]=st_game_cargo_bays(g);
            g->cost_basis[ST_GOOD_WATER]=10UL*g->cargo[ST_GOOD_WATER];
        }
        event=ST_EVENT_MEDICINE_PICKUP;
    }else if(!strcmp(kind,"morgan-laser") || !strcmp(kind,"morgan-laser-no-slot")){
        g->cargo_quests.locations[ST_REACTOR_OFFER]=ST_EVENT_NO_LOCATION;
        g->cargo_quests.reactor=5u;g->current=ST_REACTOR_NIX;g->weapon[0]=-1;
        st_game_quotes(g);
        if(st_campaign_event(g)!=ST_EVENT_REACTOR_DELIVER || st_campaign_accept(g)!=ST_TRADE_OK)return 0;
        if(!strcmp(kind,"morgan-laser-no-slot"))
            for(i=0u;i<st_shiptypes[g->ship_type].weapon_slots;i++)g->weapon[i]=0;
        event=ST_EVENT_MORGAN_LASER;
    }else return 0;
    st_game_mark_visited(g,g->current);st_game_quotes(g);
    blocked=(uint8_t)(strstr(kind,"no-berth") || strstr(kind,"passenger") ||
        strstr(kind,"unarmed") || strstr(kind,"reactor") || strstr(kind,"no-space") || strstr(kind,"no-slot"));
    if(st_campaign_event(g)!=event)return 0;
    {
        STGame trial=*g;
        uint8_t status=st_campaign_accept(&trial);
        if((status!=ST_TRADE_OK)!=blocked || (blocked && memcmp(g,&trial,sizeof(*g))))return 0;
    }
    return 1;
}

static int st_test_campaign_availability_command(int argc,char **argv){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0},bank,i;
    STGame g,restored;
    STHighScores scores;
    const char *kind;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    STAchievementState achievement,decoded;
#endif
    if(argc!=2 || strncmp(argv[1],"--campaign-available-",21u))return -1;
    kind=argv[1]+21u;
    if(!strcmp(kind,"game")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram) || !st_save_load_slots(&g,ram))return 1;
        return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
    }
    if(!strcmp(kind,"state") || !strcmp(kind,"accept") || !strcmp(kind,"sell-laser")){
        uint8_t status;
        if(fread(&g,1,sizeof(g),stdin)!=sizeof(g))return 1;
        if(!strcmp(kind,"state")){
            restored=g;status=st_campaign_accept(&restored);
            printf("{\"game_bytes\":%u,\"world\":\"%s\",\"event\":%u,\"status\":%u,\"credits\":%lu,"
                   "\"hold\":%u,\"bays\":%u,\"berths\":%u,\"capacity\":%u,\"jarek\":%u,"
                   "\"wild\":%u,\"medicine\":%u,\"reactor\":%u,\"weapon\":%d,\"rng\":%lu}\n",
                (unsigned)sizeof(g),st_system_names[g.current],(unsigned)st_campaign_event(&g),
                (unsigned)status,(unsigned long)g.credits,(unsigned)st_game_hold(&g),
                (unsigned)st_game_cargo_bays(&g),(unsigned)st_crew_occupied_berths(&g),
                (unsigned)st_crew_capacity(g.ship_type),(unsigned)g.campaign_extra.jarek,
                (unsigned)g.wild.status,(unsigned)g.campaign.medicine,
                (unsigned)g.cargo_quests.reactor,(int)g.weapon[0],(unsigned long)g.galaxy.rng_state);
            return 0;
        }
        status=!strcmp(kind,"accept")?st_campaign_accept(&g):st_game_sell_equipment(&g,ST_EQUIP_WEAPON,0u);
        if(status!=ST_TRADE_OK)return 1;
        return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
    }
    for(bank=0u;bank<ST_SAVE_RAM_BANKS;bank++){
        memset(ram,0,sizeof(ram));st_scores_clear(&scores);
        if(bank){if(!st_game_new(&g,83837UL+bank,2u))return 1;g.credits=2000UL+bank;}
        else if(!st_test_campaign_availability_setup(&g,kind))return 1;
        if(!st_career_copy_name(g.commander_name,bank?"FAMILY CAPTAIN":"CAMPAIGN TEST"))return 1;
        st_game_mark_visited(&g,g.current);st_game_quotes(&g);
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        memset(&achievement,0,sizeof(achievement));
        if(!st_ach_capture_start(&achievement,&g,20u))return 1;
        if(!bank)st_ach_ship(&achievement,g.ship_type);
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
        if(!st_save_load_slots(&restored,ram) || memcmp(&g,&restored,sizeof(g)) ||
           !st_save_slot_valid(ram,0) || !st_save_slot_valid(ram+ST_SAVE_SLOT_BYTES,0))return 1;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        if(!st_save_recover_achievements(&restored,&decoded,ram) ||
           memcmp(&g,&restored,sizeof(g)) || !st_ach_equal(&achievement,&decoded))return 1;
#endif
        if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
    }
    return 0;
}
#endif
