/* Named family careers encoded by each cartridge's current save codec.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_TITLE_CAPTAIN_FIXTURE_H
#define ST_TEST_TITLE_CAPTAIN_FIXTURE_H
#include "initial_save_fixture.h"

static int st_test_title_captain_command(int argc,char **argv){
    static const char *const names[4]={"ORION VALE","ABCDEFGHIJKLMNOPQRST","","MIRA VOSS"};
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0};
    STGame game,restored;
    STHighScores scores;
    uint8_t bank,world;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    STAchievementState achievement={0};
#endif
    if(argc!=2 || strncmp(argv[1],"--title-captain-",16u))return -1;
    if(!strcmp(argv[1],"--title-captain-state") || !strcmp(argv[1],"--title-captain-game")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram))return 1;
        if(!strcmp(argv[1],"--title-captain-state"))return st_test_initial_state(ram);
        if(!st_save_load_slots(&game,ram))return 1;
        return fwrite(&game,1,sizeof(game),stdout)==sizeof(game)?0:1;
    }
    if(strcmp(argv[1],"--title-captain-family"))return 1;
    for(bank=0u;bank<ST_SAVE_RAM_BANKS;bank++){
        memset(ram,0,sizeof(ram));st_scores_clear(&scores);
        if(bank==2u){
            if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
            continue;
        }
        if(!st_game_new(&game,83837UL+bank,2u) ||
           !st_career_copy_name(game.commander_name,names[bank]))return 1;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        memset(&achievement,0,sizeof(achievement));
        if(!st_ach_capture_start(&achievement,&game,20u))return 1;
#endif
        if(bank==3u){
            /* Purchase the real moon, then commit its named career result.
             * Viewing this completed record must not score or save again. */
            if(!st_test_terminal_moon(&game))return 1;
            game.days=173u;game.credits=1234u;
            if(!st_career_finish(&game,&scores,ST_CAREER_CHARTERED))return 1;
        }else{
            /* Match the existing direct-resume gate's generated T7 port;
             * distinct balances make loading the wrong captain visible. */
            for(world=0u;world<ST_SYSTEMS;world++)if(game.galaxy.systems[world].market.tech==7u)break;
            if(world>=ST_SYSTEMS)return 1;
            game.current=world;game.credits=bank?7654u:4321u;
            st_game_mark_visited(&game,world);st_game_quotes(&game);
        }
        /* Keep the existing title latency fixture's one valid copy. This
         * checks the same 12-frame resume contract, with named careers. */
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        st_ach_observe(&achievement,&game);
        memcpy(achievement.acknowledged,achievement.profile,ST_ACH_MASK_BYTES);
        if(!st_save_store_achievement_slots(ram,&game,&scores,&achievement))return 1;
#else
        if(!st_save_store_profile_slots(ram,&game,&scores))return 1;
#endif
        if(!st_save_load_slots(&restored,ram) || memcmp(&game,&restored,sizeof(game)) ||
           !st_save_slot_valid(ram,0) || st_save_slot_valid(ram+ST_SAVE_SLOT_BYTES,0))return 1;
        if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
    }
    return 0;
}
#endif
