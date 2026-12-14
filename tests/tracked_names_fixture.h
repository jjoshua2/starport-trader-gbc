/* Natural legacy surveys and accepted Classic objectives for native headers.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_TRACKED_NAMES_FIXTURE_H
#define ST_TEST_TRACKED_NAMES_FIXTURE_H
#include "career.h"
#include "campaign.h"
#include "map_projection.h"
#ifdef ST_ACHIEVEMENT_SAVE_LAB
#include "achievement_legacy.h"
#include "news.h"
#endif

static int st_test_tracked_names_catalog(void){
    uint8_t i;
    putchar('[');
    for(i=0u;i<ST_SYSTEMS;i++){
        /* T: + space, full catalog name, separator, and 187 pc must fit.
         * This also guards future catalog edits without changing the ABI. */
        if(3u+strlen(st_system_names[i])+1u+6u>20u)return 1;
        printf("%s\"%s\"",i?",":"",st_system_names[i]);
    }
    puts("]");return 0;
}

static int st_test_tracked_names_state(const STGame *g
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    ,const STAchievementState *achievement
#endif
){
    uint8_t i,worlds[ST_MAP_QUEST_MAX],n=st_map_quest_targets(g,worlds);
    printf("{\"game_bytes\":%u,\"pin_offset\":%u,\"pin\":%u,\"current\":%u,"
           "\"tracked\":%u,\"fuel\":%u,\"capacity\":%u,\"next\":%u,\"known\":[",
        (unsigned)sizeof(*g),(unsigned)(offsetof(STGame,career_extension)+ST_QUEST_PIN_BYTE),
        (unsigned)g->career_extension[ST_QUEST_PIN_BYTE],(unsigned)g->current,
        (unsigned)st_map_pinned_world(g),(unsigned)g->fuel,(unsigned)st_game_fuel_tanks(g),
        (unsigned)st_map_next_target(g,g->current,1u));
    for(i=0u;i<n;i++)printf("%s%u",i?",":"",(unsigned)worlds[i]);
    printf("],\"worlds\":[");
    for(i=0u;i<ST_SYSTEMS;i++){
        const STSystem *s=&g->galaxy.systems[i];
        printf("%s{\"name\":\"%s\",\"distance\":%u,\"reachable\":%u,\"wormhole\":%u,"
               "\"fee\":%u,\"tech\":%u,\"column\":%u,\"row\":%u}",
            i?",":"",st_system_names[i],
            (unsigned)st_travel_distance(&g->galaxy.systems[g->current],s),
            (unsigned)st_map_is_reachable(g,i),(unsigned)st_is_wormhole_route(&g->galaxy,g->current,i),
            (unsigned)(25u*st_game_fuel_cost(g)),(unsigned)s->market.tech,
            (unsigned)st_map_column(s),(unsigned)st_map_row(s));
    }
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    printf("],\"survey\":{\"phase\":%u,\"read\":%u,\"origin\":%u,\"target\":%u,"
           "\"paid\":%u,\"captain\":\"%s\"}",
        (unsigned)achievement->assignment.phase,(unsigned)achievement->assignment.read,
        (unsigned)achievement->assignment.origin,(unsigned)achievement->assignment.target,
        (unsigned)st_legacy_paid(achievement),achievement->assignment.name);
#else
    putchar(']');
#endif
    puts("}");return 0;
}

#ifdef ST_ACHIEVEMENT_SAVE_LAB
static int st_test_tracked_names_survey(STGame *g,STHighScores *scores,
    STAchievementState *achievement,uint8_t *ram,uint32_t seed){
    STAchievementStory story;
    STAchAction action;
    uint8_t fact;
    /* Preserve a genuine completed captain in this career bank. As in the
     * existing legacy fixture, the prior accomplishment is a fixture boundary;
     * the ending, archive, current offer, paid paper and acceptance are real. */
    if(!st_game_new(g,97001UL,0u) ||
       !st_career_copy_name(g->commander_name,"MIRA VOSS") ||
       !st_ach_capture_start(achievement,g,20u))return 0;
    st_ach_record(achievement,ST_ACH_CARTOGRAPHER);
    if(!st_save_store_achievement_slots(ram,g,scores,achievement))return 0;
    g->campaign.moon_bought=1u;g->current=ST_EVENT_UTOPIA;
    if(!st_career_finish(g,scores,ST_CAREER_CHARTERED))return 0;
    st_ach_observe(achievement,g);
    if(!st_save_store_achievement_slots(ram,g,scores,achievement) ||
       !st_save_find_achievement_story(&story,ram,"ORION VALE",&fact) ||
       strcmp(story.name,"MIRA VOSS"))return 0;
    /* These seeds naturally select the reported long-name destinations.
     * No changed assignment, world position, current port, stock or fuel. */
    if(!st_game_new(g,seed,0u) || !st_career_copy_name(g->commander_name,"ORION VALE"))return 0;
    st_ach_begin(achievement);
    if(!st_ach_capture_start(achievement,g,20u) || !st_legacy_offer(achievement,g,ram) ||
       strcmp(st_system_names[achievement->assignment.origin],seed==97006UL?"Nelvana":"Hades") ||
       strcmp(st_system_names[achievement->assignment.target],seed==97006UL?"Omphalos":"Courteney") ||
       st_travel_distance(&g->galaxy.systems[g->current],
           &g->galaxy.systems[achievement->assignment.target])!=(seed==97006UL?8u:7u) ||
       st_legacy_paid(achievement))return 0;
    st_ach_action_capture(&action,g,ST_ACH_ACT_NEWS,0u);
    if(st_news_buy(g)!=ST_TRADE_OK)return 0;
    st_ach_action_commit(achievement,&action,g,1u,ST_TRADE_OK,0);
    if(!st_legacy_read(achievement,g) || !st_legacy_accept(achievement,g))return 0;
    st_map_pin(g,achievement->assignment.target,1u);
    return g->career_extension[ST_QUEST_PIN_BYTE]==ST_QUEST_PIN_SURVEY;
}
#endif

static int st_test_tracked_names_command(int argc,char **argv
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
    if(argc!=2 || strncmp(argv[1],"--tracked-names-",16u))return -1;
    kind=argv[1]+16u;
    if(!strcmp(kind,"catalog"))return st_test_tracked_names_catalog();
    if(!strcmp(kind,"state") || !strcmp(kind,"game")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram))return 1;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        if(!st_save_recover_achievements(&g,achievement,ram))return 1;
#else
        if(!st_save_load_slots(&g,ram))return 1;
#endif
        if(!strcmp(kind,"game"))return fwrite(&g,1,sizeof(g),stdout)==sizeof(g)?0:1;
        return st_test_tracked_names_state(&g
#ifdef ST_ACHIEVEMENT_SAVE_LAB
            ,achievement
#endif
        );
    }
    if(strcmp(kind,"classic") && strcmp(kind,"untracked") && strcmp(kind,"stale")
#ifdef ST_ACHIEVEMENT_SAVE_LAB
       && strcmp(kind,"omphalos") && strcmp(kind,"courteney")
#endif
    )return 1;
    for(bank=0u;bank<ST_SAVE_RAM_BANKS;bank++){
        memset(ram,0,sizeof(ram));st_scores_clear(&scores);
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        memset(achievement,0,sizeof(*achievement));
        if(!bank && (!strcmp(kind,"omphalos") || !strcmp(kind,"courteney"))){
            if(!st_test_tracked_names_survey(&g,&scores,achievement,ram,
                !strcmp(kind,"omphalos")?97006UL:97009UL))return 1;
        }else
#endif
        {
            if(!st_game_new(&g,83837UL+bank,2u) ||
               !st_career_copy_name(g.commander_name,bank?"FAMILY CAPTAIN":"MAP CAPTAIN"))return 1;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
            if(!st_ach_capture_start(achievement,&g,20u))return 1;
#endif
            if(bank)g.credits=2000UL+bank;
            else if(strcmp(kind,"untracked")){
                /* A landed boundary at the generated medicine offer. Accept
                 * and (for stale) complete through the real campaign API. */
                for(i=0u;i<ST_SYSTEMS;i++){
                    g.current=i;
                    if(st_campaign_event(&g)==ST_EVENT_MEDICINE_PICKUP)break;
                }
                if(i==ST_SYSTEMS || st_campaign_accept(&g)!=ST_TRADE_OK)return 1;
                st_map_pin(&g,ST_EVENT_JAPORI,0u);
                if(g.career_extension[ST_QUEST_PIN_BYTE]!=ST_QUEST_PIN_MEDICINE)return 1;
                if(!strcmp(kind,"stale")){
                    g.current=ST_EVENT_JAPORI;
                    if(st_campaign_event(&g)!=ST_EVENT_MEDICINE_DELIVERY ||
                       st_campaign_accept(&g)!=ST_TRADE_OK || st_map_pinned_world(&g)!=ST_SYSTEMS)return 1;
                }
                st_game_mark_visited(&g,g.current);st_game_quotes(&g);
            }
        }
#ifdef ST_ACHIEVEMENT_SAVE_LAB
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
