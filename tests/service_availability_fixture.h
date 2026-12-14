/* Service boundaries encoded by each production save codec.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_SERVICE_AVAILABILITY_FIXTURE_H
#define ST_TEST_SERVICE_AVAILABILITY_FIXTURE_H
#include "initial_save_fixture.h"
#include "mercenary.h"
#include "news.h"
#include "recovery.h"

static int st_test_service_setup(STGame *g,const char *kind){
    uint8_t reserve=(uint8_t)(strstr(kind,"reserve")!=0);
    uint8_t below=(uint8_t)(strstr(kind,"below")!=0);
    uint8_t hire=(uint8_t)!strncmp(kind,"hire-",5u);
    uint8_t pod=(uint8_t)!strncmp(kind,"pod-",4u);
    uint8_t news=(uint8_t)!strncmp(kind,"news-",5u);
    uint32_t cost;
    if(!hire && !pod && !news)return 0;
    if(!st_game_new(g,83837UL,2u))return 0;
    g->credits=200000UL;g->galaxy.systems[g->current].market.tech=7u;
    if(st_game_purchase_ship(g,!strcmp(kind,"hire-full")?7u:4u)!=ST_TRADE_OK)return 0;
    g->preferences=reserve?ST_PREF_RESERVE:0u;
    if(hire){
        if(!strcmp(kind,"hire-jarek")){
            g->current=g->campaign_extra.jarek_location;
            if(g->current>=ST_SYSTEMS || st_campaign_accept(g)!=ST_TRADE_OK)return 0;
        }else if(!strcmp(kind,"hire-wild") || !strcmp(kind,"hire-zeethibal")){
            g->current=g->wild.location;
            if(g->current>=ST_SYSTEMS)return 0;
            g->galaxy.systems[g->current].market.tech=7u;
            if(st_game_buy_equipment(g,ST_EQUIP_WEAPON,1u)!=ST_TRADE_OK)return 0;
            st_game_set_police_score(g,-6);
            if(st_campaign_accept(g)!=ST_TRADE_OK)return 0;
            if(!strcmp(kind,"hire-zeethibal")){
                g->current=ST_EVENT_KRAVAT;
                if(st_campaign_accept(g)!=ST_TRADE_OK)return 0;
            }
        }
        g->current=g->mercenaries.home[0];g->credits=0u;
        if(!strcmp(kind,"hire-contract"))g->services.crew_roles=1u<<ST_SKILL_PILOT;
        else if(!strcmp(kind,"hire-full")){
            g->mercenaries.aboard[0]=1u;g->mercenaries.aboard[1]=2u;
            g->current=g->mercenaries.home[2];
        }else if(!strcmp(kind,"hire-none") || !strcmp(kind,"hire-zeethibal")){
            g->current=50u;
        }else if(strcmp(kind,"hire-free") && strcmp(kind,"hire-jarek") && strcmp(kind,"hire-wild"))return 0;
        st_crew_refresh(g);
        return 1;
    }
    g->services.crew_roles=1u<<ST_SKILL_PILOT;
    if(news){g->services.escape_pod=1u;g->services.insurance=1u;}
    st_crew_refresh(g);
    cost=pod?ST_ESCAPE_POD_COST:(uint32_t)g->difficulty+1u;
    g->credits=cost+(reserve?st_game_next_service_cost(g):0u)-below;
    if(!strcmp(kind,"pod-reserve-zero"))g->credits=st_game_next_service_cost(g);
    if(!strcmp(kind,"pod-low-tech")){
        g->galaxy.systems[g->current].market.tech=st_shiptypes[0].min_tech-1u;
        g->credits=100000UL;
    }
    if(strstr(kind,"auto"))g->preferences|=ST_PREF_NEWS_AUTO;
    if(!strcmp(kind,"news-paid") && st_news_buy(g)!=ST_TRADE_OK)return 0;
    return 1;
}

static int st_test_service_state(const STGame *g){
    uint8_t offer=st_mercenary_offer(g);
    printf("{\"game_bytes\":%u,\"credits\":%lu,\"spendable\":%lu,\"fees\":%lu,"
           "\"preferences\":%u,\"pod\":%u,\"insurance\":%u,\"paid\":%u,"
           "\"news_cost\":%u,\"offer\":%u,\"wage\":%u,\"berths\":%u,\"capacity\":%u,"
           "\"crew\":[%u,%u],\"pod_status\":%u,\"hire_status\":%u,\"news_status\":%u}\n",
        (unsigned)sizeof(*g),(unsigned long)g->credits,(unsigned long)st_game_spendable(g),
        (unsigned long)st_game_next_service_cost(g),(unsigned)g->preferences,
        (unsigned)g->services.escape_pod,(unsigned)g->services.insurance,(unsigned)g->news_paid,
        (unsigned)g->difficulty+1u,(unsigned)offer,(unsigned)st_mercenary_wage(g,offer),
        (unsigned)st_crew_occupied_berths(g),(unsigned)st_crew_capacity(g->ship_type),
        (unsigned)g->mercenaries.aboard[0],(unsigned)g->mercenaries.aboard[1],
        (unsigned)st_recovery_pod_status(g),(unsigned)st_mercenary_hire_status(g,offer),
        (unsigned)st_news_buy_status(g));
    return 0;
}

static int st_test_service_command(int argc,char **argv){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0},bank,i,status;
    STGame g,restored;
    STHighScores scores;
    const char *kind;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    STAchievementState achievement,decoded;
#endif
    if(argc!=2 || strncmp(argv[1],"--service-ui-",13u))return -1;
    kind=argv[1]+13u;
    if(!strcmp(kind,"game")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram) || !st_save_load_slots(&g,ram))return 1;
        return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
    }
    if(!strcmp(kind,"state") || !strncmp(kind,"apply-",6u)){
        if(fread(&g,1,sizeof(g),stdin)!=sizeof(g))return 1;
        if(!strcmp(kind,"state"))return st_test_service_state(&g);
        if(!strcmp(kind,"apply-pod"))status=st_recovery_buy_pod(&g);
        else if(!strcmp(kind,"apply-hire"))status=st_mercenary_hire(&g,st_mercenary_offer(&g));
        else if(!strcmp(kind,"apply-news"))status=st_news_buy(&g);
        else return 1;
        if(status!=ST_TRADE_OK)return 1;
        return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
    }
    for(bank=0u;bank<ST_SAVE_RAM_BANKS;bank++){
        memset(ram,0,sizeof(ram));st_scores_clear(&scores);
        if(bank){if(!st_game_new(&g,83837UL+bank,2u))return 1;g.credits=2000UL+bank;}
        else if(!st_test_service_setup(&g,kind))return 1;
        if(!st_career_copy_name(g.commander_name,bank?"FAMILY CAPTAIN":"SERVICE TEST"))return 1;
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
        if(!st_save_load_slots(&restored,ram) || memcmp(&g,&restored,sizeof(g)))return 1;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        if(!st_save_recover_achievements(&restored,&decoded,ram) ||
           memcmp(&g,&restored,sizeof(g)) || !st_ach_equal(&achievement,&decoded))return 1;
#endif
        if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
    }
    return 0;
}
#endif
