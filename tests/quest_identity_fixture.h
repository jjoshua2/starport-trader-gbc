/* Same-world quest identities, encoded by the current integrated save codec.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_QUEST_IDENTITY_FIXTURE_H
#define ST_TEST_QUEST_IDENTITY_FIXTURE_H
#include "achievement_legacy.h"
#include "boss_quests.h"
#include "career.h"
#include "map_projection.h"
#include "news.h"

static int st_test_quest_identity_state(uint8_t *ram,STAchievementState *achievement){
    STGame game;
    uint8_t i,worlds[ST_MAP_QUEST_MAX],n,pinned;
    const STLegacyAssignment *q=&achievement->assignment;
    if(!st_save_recover_achievements(&game,achievement,ram))return 1;
    n=st_map_quest_targets(&game,worlds);pinned=st_map_pinned_world(&game);
    printf("{\"pin_id\":%u,\"pinned_world\":",(unsigned)game.career_extension[ST_QUEST_PIN_BYTE]);
    if(pinned<ST_SYSTEMS)printf("\"%s\"",st_system_names[pinned]);else printf("null");
    printf(",\"current\":\"%s\",\"days\":%u,\"credits\":%lu,\"monster_status\":%u,"
           "\"monster_hull\":%u,\"moon\":%u,\"survey\":{\"phase\":%u,\"read\":%u,"
           "\"origin\":\"%s\",\"target\":\"%s\",\"paid\":%u,\"captain\":\"%s\"},\"targets\":[",
        st_system_names[game.current],(unsigned)game.days,(unsigned long)game.credits,
        (unsigned)game.monster_status,(unsigned)st_boss_monster_hull(&game),
        (unsigned)game.campaign.moon_bought,(unsigned)q->phase,(unsigned)q->read,
        st_system_names[q->origin],st_system_names[q->target],(unsigned)st_legacy_paid(achievement),q->name);
    for(i=0u;i<n;i++)printf("%s\"%s\"",i?",":"",st_system_names[worlds[i]]);
    puts("]}");return 0;
}

static int st_test_quest_identity_command(int argc,char **argv,STAchievementState *achievement){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0};
    STGame game,restored;
    STHighScores scores;
    STAchievementState decoded;
    STAchievementStory story;
    STAchAction action;
    uint8_t bank,i,fact,pin;
    if(argc!=2 || strncmp(argv[1],"--quest-identity-",17u))return -1;
    if(!strcmp(argv[1],"--quest-identity-state")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram))return 1;
        return st_test_quest_identity_state(ram,achievement);
    }
    if(!strcmp(argv[1],"--quest-identity-monster"))pin=7u;
    else if(!strcmp(argv[1],"--quest-identity-survey"))pin=10u;
    else return 1;
    for(bank=0u;bank<ST_SAVE_RAM_BANKS;bank++){
        memset(ram,0,sizeof(ram));memset(achievement,0,sizeof(*achievement));
        st_scores_clear(&scores);
        if(!bank){
            /* Match test_live_legacy's archived captain setup. The previous
             * accomplishment is a fixture; the completed result and history
             * are committed through the ordinary career/profile APIs. */
            if(!st_game_new(&game,97001UL,0u) ||
               !st_career_copy_name(game.commander_name,"MIRA VOSS") ||
               !st_ach_capture_start(achievement,&game,20u))return 1;
            st_ach_record(achievement,ST_ACH_CARTOGRAPHER);
            if(!st_save_store_achievement_slots(ram,&game,&scores,achievement))return 1;
            game.campaign.moon_bought=1u;game.current=ST_EVENT_UTOPIA;
            if(!st_career_finish(&game,&scores,ST_CAREER_CHARTERED))return 1;
            st_ach_observe(achievement,&game);
            if(!st_save_store_achievement_slots(ram,&game,&scores,achievement) ||
               !st_save_find_achievement_story(&story,ram,"ORION VALE",&fact) ||
               strcmp(story.name,"MIRA VOSS"))return 1;
            /* Seed 97056 genuinely offers Vandor -> Acamar. Never overwrite
             * assignment origin/target or bypass offer/read/accept validation. */
            if(!st_game_new(&game,97056UL,0u) ||
               !st_career_copy_name(game.commander_name,"ORION VALE"))return 1;
            st_ach_begin(achievement);
            if(!st_ach_capture_start(achievement,&game,20u) ||
               !st_legacy_offer(achievement,&game,ram) ||
               strcmp(st_system_names[achievement->assignment.origin],"Vandor") ||
               achievement->assignment.target!=ST_BOSS_ACAMAR || st_legacy_paid(achievement))return 1;
            st_ach_action_capture(&action,&game,ST_ACH_ACT_NEWS,0u);
            if(st_news_buy(&game)!=ST_TRADE_OK)return 1;
            st_ach_action_commit(achievement,&action,&game,1u,ST_TRADE_OK,0);
            if(!st_legacy_read(achievement,&game) || !st_legacy_accept(achievement,&game))return 1;
            /* Valid reward-stage and purchased-moon boundaries, shared with
             * quest_log_fixture.h. Travel and the 15000-credit claim remain
             * real cartridge actions, with the generated galaxy untouched. */
            game.campaign.moon_bought=1u;
            game.monster_status=2u;game.monster_offer=ST_EVENT_NO_LOCATION;
            st_boss_set_monster_hull(&game,0u);
            st_map_pin(&game,ST_BOSS_ACAMAR,(uint8_t)(pin==10u));
            if(game.career_extension[ST_QUEST_PIN_BYTE]!=pin || !st_boss_valid(&game))return 1;
        }else{
            if(!st_game_new(&game,83837UL+bank,2u) ||
               !st_career_copy_name(game.commander_name,"FAMILY CAPTAIN") ||
               !st_ach_capture_start(achievement,&game,20u))return 1;
            game.credits=2000UL+bank;
        }
        st_ach_observe(achievement,&game);
        memcpy(achievement->acknowledged,achievement->profile,ST_ACH_MASK_BYTES);
        for(i=0u;i<2u;i++)
            if(!st_save_store_achievement_slots(ram,&game,&scores,achievement))return 1;
        if(!st_save_recover_achievements(&restored,&decoded,ram) ||
           memcmp(&game,&restored,sizeof(game)) || !st_ach_equal(achievement,&decoded) ||
           !st_save_slot_valid(ram,0) || !st_save_slot_valid(ram+ST_SAVE_SLOT_BYTES,0))return 1;
        if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
    }
    return 0;
}
#endif
