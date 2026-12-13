/* Current-codec Flight School fixtures. Native tests execute the drill and
 * all publication/retry controls; no fixture contains a training token.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_TRAINING_SAVE_FIXTURE_H
#define ST_TEST_TRAINING_SAVE_FIXTURE_H
#include "initial_save_fixture.h"

static int st_test_training_command(int argc,char **argv){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0};
    STGame game,restored;
    STHighScores scores;
    STAchievementState state={0},decoded;
    STAchAction action;
    uint8_t bank,i,good,durable;
    if(argc!=2 || strncmp(argv[1],"--training-",11u))return -1;
    if(!strcmp(argv[1],"--training-state")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram))return 1;
        /* This is the raw CRC codec, never the cartridge reader that
         * overlays the independent token onto the decoded profile. */
        printf("{\"token\":%u,\"record\":",(unsigned)ram[ST_SAVE_RAM_BANK_BYTES-3u]);
        if(st_test_initial_state(ram))return 1;
        puts("}");return 0;
    }
    durable=(uint8_t)!strcmp(argv[1],"--training-durable-fixture");
    if(!durable && strcmp(argv[1],"--training-fixture"))return 1;
    for(bank=0u;bank<ST_SAVE_RAM_BANKS;bank++){
        memset(ram,0,sizeof(ram));
        if(bank==2u){
            if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
            continue;
        }
        st_scores_clear(&scores);memset(&state,0,sizeof(state));
        if(!st_game_new(&game,83837UL+bank,2u) ||
           !st_ach_capture_start(&state,&game,20u))return 1;
        if(bank==1u){
            /* A genuine earlier retirement gives the selected active
             * family meaningful progress and ranking bytes. */
            if(!st_career_copy_name(game.commander_name,"PRIOR CAPTAIN") ||
               !st_career_finish(&game,&scores,ST_CAREER_RETIRED))return 1;
            st_ach_observe(&state,&game);
            if(!st_save_store_achievement_slots(ram,&game,&scores,&state))return 1;
            st_ach_begin(&state);
            if(!st_game_new(&game,83847UL+bank,2u) ||
               !st_ach_capture_start(&state,&game,20u) ||
               !st_career_copy_name(game.commander_name,"TRAINING CAPTAIN"))return 1;
            /* Actual accepted market commands produce nonzero accounting
             * and an unrelated award. Training must preserve both. */
            for(good=0u;good<ST_GOODS;good++){
                st_ach_action_capture(&action,&game,ST_ACH_ACT_BUY,good);
                if(st_game_buy(&game,good,1u)!=ST_TRADE_OK)continue;
                st_ach_action_commit(&state,&action,&game,1u,0u,0);
                st_ach_action_capture(&action,&game,ST_ACH_ACT_SELL,good);
                if(st_game_sell(&game,good,1u)!=ST_TRADE_OK)return 1;
                st_ach_action_commit(&state,&action,&game,1u,0u,0);
                break;
            }
            if(good==ST_GOODS)return 1;
            if(durable)st_ach_training_complete(&state);
        }else{
            if(!st_career_copy_name(game.commander_name,"FAMILY CAPTAIN"))return 1;
            game.credits=2000UL+bank;
        }
        st_ach_observe(&state,&game);
        memcpy(state.acknowledged,state.profile,ST_ACH_MASK_BYTES);
        for(i=0u;i<2u;i++)
            if(!st_save_store_achievement_slots(ram,&game,&scores,&state))return 1;
        if(!st_save_load_slots(&restored,ram) || memcmp(&game,&restored,sizeof(game)) ||
           !st_save_load_achievements(&decoded,ram) || !st_ach_equal(&state,&decoded) ||
           !st_save_slot_valid(ram,0) || !st_save_slot_valid(ram+ST_SAVE_SLOT_BYTES,0) ||
           ram[ST_SAVE_RAM_BANK_BYTES-3u])return 1;
        if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
    }
    return 0;
}
#endif
