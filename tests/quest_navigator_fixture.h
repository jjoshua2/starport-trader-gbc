/* Generated quest destinations and current-codec family saves.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_QUEST_NAVIGATOR_FIXTURE_H
#define ST_TEST_QUEST_NAVIGATOR_FIXTURE_H
#include "average_prices_fixture.h"
#include "quest_log_fixture.h"
#include "scenario_rules.h"

static int st_test_quest_nav_setup(STGame *g,const char *kind){
    uint32_t seed;
    uint8_t i;
    if(!strcmp(kind,"route")){
        /* The existing --quest-navigator/local-trade-chart geometry. */
        if(!st_test_average_route(g))return 0;
        g->campaign.moon_bought=1u;g->campaign.medicine=1u;
        g->experiment_status=1u;g->experiment_offer=ST_EVENT_NO_LOCATION;
        return st_map_next_target(g,g->current,1u)==27u &&
            st_map_next_quest(g,27u,1u)==ST_EVENT_JAPORI;
    }
    if(!strcmp(kind,"empty"))return st_game_new(g,83837UL,2u);
    if(!strcmp(kind,"pages")){
        for(seed=1u;seed<=512u;seed++){
            if(!st_game_new(g,seed,2u))return 0;
            g->current=ST_BOSS_ACAMAR;
            if(!st_test_quest_overflow(g,1u))return 0;
            /* Current Monster, undisclosed artifact and distant moon share
             * the same real galaxy with a reachable second-page reward. */
            if(st_map_is_reachable(g,ST_REACTOR_NIX) &&
               !st_map_is_reachable(g,ST_EVENT_UTOPIA))return 1;
        }
        return 0;
    }
    if(strcmp(kind,"wormhole") && strcmp(kind,"network"))return 0;
    for(seed=1u;seed<=1024u;seed++){
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        if(!strcmp(kind,"network")){
            if(!st_game_new_commander_scenario(g,seed,2u,5u,5u,5u,5u,20u,ST_RULE_NETWORK))return 0;
        }else
#else
        if(!strcmp(kind,"network"))return 0;
#endif
        if(!st_game_new(g,seed,2u))return 0;
        for(i=0u;i<ST_WORMHOLES;i++)if(g->galaxy.wormholes[i]==ST_EVENT_UTOPIA){
            /* Classic enters the next gate; Network additionally reaches
             * the previous one. Never rewrite generated gate positions. */
            g->current=g->galaxy.wormholes[!strcmp(kind,"network")?
                (i+1u)%ST_WORMHOLES:(i?i-1u:ST_WORMHOLES-1u)];
            g->campaign.moon_bought=1u;g->fuel=0u;
            g->credits=!strcmp(kind,"network")?20000UL:49UL;
            g->debt=!strcmp(kind,"network")?100001UL:0UL;
            if(!st_map_is_reachable(g,ST_EVENT_UTOPIA))return 0;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
            if(!strcmp(kind,"network")){
                STGame classic=*g;classic.galaxy.scenario=ST_RULE_CLASSIC;
                if(st_map_is_reachable(&classic,ST_EVENT_UTOPIA))return 0;
            }
#endif
            return 1;
        }
    }
    return 0;
}

static int st_test_quest_nav_state(const STGame *g){
    uint8_t id;
    STGame selected=*g;
    printf("{\"game_bytes\":%u,\"pin_offset\":%u,\"current\":%u,\"world\":\"%s\","
           "\"credits\":%lu,\"debt\":%lu,\"fuel\":%u,\"days\":%u,\"pin\":%u,"
           "\"experiment\":%u,\"scenario\":%u,\"next\":%u,\"goals\":[",
        (unsigned)sizeof(*g),(unsigned)(offsetof(STGame,career_extension)+ST_QUEST_PIN_BYTE),
        (unsigned)g->current,st_system_names[g->current],(unsigned long)g->credits,
        (unsigned long)g->debt,(unsigned)g->fuel,(unsigned)g->days,
        (unsigned)g->career_extension[ST_QUEST_PIN_BYTE],(unsigned)g->experiment_status,
#ifdef ST_ACHIEVEMENT_REVIEW
        (unsigned)g->galaxy.scenario,
#else
        0u,
#endif
        (unsigned)st_map_next_target(g,g->current,1u));
    for(id=1u;id<=ST_QUEST_PIN_SURVEY;id++){
        uint8_t world;
        selected.career_extension[ST_QUEST_PIN_BYTE]=id;
        world=st_map_pinned_world(&selected);
        printf("%s{\"id\":%u,\"world\":%u",id>1u?",":"",(unsigned)id,(unsigned)world);
        if(world<ST_SYSTEMS){
            STVoyagePreview p;st_map_voyage_preview(g,world,0u,&p);
            printf(",\"name\":\"%s\",\"reachable\":%u,\"wormhole\":%u,\"distance\":%u,"
                   "\"travel_status\":%u,\"required_cash\":%lu",
                st_system_names[world],(unsigned)st_map_is_reachable(g,world),
                (unsigned)st_is_wormhole_route(&g->galaxy,g->current,world),
                (unsigned)st_travel_distance(&g->galaxy.systems[g->current],&g->galaxy.systems[world]),
                (unsigned)p.status,(unsigned long)p.required_cash);
        }
        putchar('}');
    }
    puts("]}");return 0;
}

static int st_test_quest_navigator_command(int argc,char **argv
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    ,STAchievementState *achievement
#endif
){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0},bank,i;
    STGame g,restored;
    STHighScores scores;
    const char *kind;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    STAchievementState decoded;
#endif
    if(argc!=2 || strncmp(argv[1],"--quest-nav-",12u))return -1;
    kind=argv[1]+12u;
    if(!strcmp(kind,"state") || !strcmp(kind,"game")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram))return 1;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        if(!st_save_recover_achievements(&g,achievement,ram))return 1;
#else
        if(!st_save_load_slots(&g,ram))return 1;
#endif
        if(!strcmp(kind,"state"))return st_test_quest_nav_state(&g);
        return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
    }
    for(bank=0u;bank<ST_SAVE_RAM_BANKS;bank++){
        memset(ram,0,sizeof(ram));st_scores_clear(&scores);
        if(bank){if(!st_game_new(&g,83837UL+bank,2u))return 1;g.credits=2000UL+bank;}
        else if(!st_test_quest_nav_setup(&g,kind))return 1;
        if(!st_career_copy_name(g.commander_name,bank?"FAMILY CAPTAIN":"QUEST NAVIGATOR"))return 1;
        st_game_mark_visited(&g,g.current);st_game_quotes(&g);
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        memset(achievement,0,sizeof(*achievement));
        if(!bank && !strcmp(kind,"network")){
            STGame prior;
            STProfileProgress progress;
            /* Grant Network's actual prerequisite through the observer,
             * using the real experiment accept/stop APIs and a completed
             * prior-captain boundary, then begin the current career. */
            if(!st_game_new(&prior,83837UL,2u) || !st_ach_capture_start(achievement,&prior,20u) ||
               !st_save_store_achievement_slots(ram,&prior,&scores,achievement))return 1;
            prior.current=prior.experiment_offer;
            if(st_campaign_event(&prior)!=ST_EVENT_EXPERIMENT_OFFER || st_campaign_accept(&prior)!=ST_TRADE_OK)return 1;
            prior.current=ST_EX_DALED;
            if(st_campaign_event(&prior)!=ST_EVENT_EXPERIMENT_STOP || st_campaign_accept(&prior)!=ST_TRADE_OK)return 1;
            prior.campaign.moon_bought=1u;prior.current=ST_EVENT_UTOPIA;
            if(!st_career_finish(&prior,&scores,ST_CAREER_CHARTERED))return 1;
            st_ach_observe(achievement,&prior);
            if(!st_save_store_achievement_slots(ram,&prior,&scores,achievement) ||
               !st_save_load_progress_slots(&progress,ram) || !progress.moon_victories ||
               !st_ach_prepare_career(achievement,achievement,progress.moon_victories,
                   1u,ST_ACH_BONUS_NETWORK,g.difficulty,20u,0UL))return 1;
            /* Mode 1 chooses an already unlocked rule; it consumes no seed. */
        }
        if(!st_ach_capture_start(achievement,&g,20u))return 1;
        st_ach_observe(achievement,&g);
        memcpy(achievement->acknowledged,achievement->profile,ST_ACH_MASK_BYTES);
#endif
        for(i=0u;i<2u;i++){
#ifdef ST_ACHIEVEMENT_SAVE_LAB
            if(!st_save_store_achievement_slots(ram,&g,&scores,achievement))return 1;
#else
            if(!st_save_store_profile_slots(ram,&g,&scores))return 1;
#endif
        }
        if(!st_save_load_slots(&restored,ram) || memcmp(&g,&restored,sizeof(g)) ||
           !st_save_slot_valid(ram,0) || !st_save_slot_valid(ram+ST_SAVE_SLOT_BYTES,0))return 1;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        if(!st_save_recover_achievements(&restored,&decoded,ram) ||
           memcmp(&g,&restored,sizeof(g)) || !st_ach_equal(achievement,&decoded))return 1;
#endif
        if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
    }
    return 0;
}
#endif
