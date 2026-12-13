/* Current-codec orbital quantity fixtures and read-only controller oracles.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_ORBITAL_CONFIRM_FIXTURE_H
#define ST_TEST_ORBITAL_CONFIRM_FIXTURE_H
#include "initial_save_fixture.h"
#include "cargo_quests.h"

static int st_test_orbital_command(int argc,char **argv){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0};
    STGame game,restored;
    STHighScores scores;
    uint8_t bank,i,sell,meltdown;
    uint32_t credits;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    STAchievementState achievement={0},decoded;
#endif
    const char *command;
    if(argc!=2 || strncmp(argv[1],"--orbital-",10u))return -1;
    command=argv[1]+10u;
    if(!strcmp(command,"state") || !strcmp(command,"game") ||
       !strcmp(command,"expect-buy") || !strcmp(command,"expect-sell") ||
       !strcmp(command,"expect-decline")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram) ||
           !st_save_load_slots(&game,ram) || !st_save_load_scores_slots(&scores,ram))return 1;
        if(!strcmp(command,"state"))return st_test_initial_state(ram);
        if(strncmp(command,"expect-",7u))
            return fwrite(&game,1,sizeof(game),stdout)==sizeof(game)?0:1;
        if(!strcmp(command,"expect-decline")){
            if(st_game_encounter_action(&game,ST_ENC_ACTION_IGNORE)!=ST_ENC_OUTCOME_ADVANCED)return 1;
        }else{
            uint8_t action=!strcmp(command,"expect-buy")?ST_ENC_ACTION_BUY:ST_ENC_ACTION_SELL;
            if(st_game_encounter_trade_amount(&game,action,ST_GOOD_WATER,1u)!=ST_ENC_OUTCOME_TRADED)return 1;
        }
        if(game.game_over && !st_career_finish(&game,&scores,ST_CAREER_DEFEAT))return 1;
        return fwrite(&game,1,sizeof(game),stdout)==sizeof(game)?0:1;
    }
    sell=(uint8_t)!strcmp(command,"sell-normal");
    meltdown=(uint8_t)!strncmp(command,"meltdown-",9u);
    if(!strcmp(command,"buy-zero") || !strcmp(command,"meltdown-zero"))credits=0u;
    else if(!strcmp(command,"buy-below"))credits=29u;
    else if(!strcmp(command,"buy-exact") || !strcmp(command,"meltdown-exact"))credits=30u;
    else if(!strcmp(command,"buy-normal") || sell)credits=1000u;
    else return 1;
    for(bank=0u;bank<ST_SAVE_RAM_BANKS;bank++){
        memset(ram,0,sizeof(ram));st_scores_clear(&scores);
        if(!st_game_new(&game,83837UL+bank,2u))return 1;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        memset(&achievement,0,sizeof(achievement));
        if(!st_ach_capture_start(&achievement,&game,20u))return 1;
#endif
        if(!bank){
            STEncounterSession *s=&game.encounter.session;
            uint8_t action=sell?ST_ENC_ACTION_SELL:ST_ENC_ACTION_BUY;
            /* Same legal Water offer and pending-arrival construction as
             * --enc-action-buy/sell/meltdown-buy. Eligibility is independent
             * of cash; assert the fixed offer again after setting credits.
             * No live emulator memory is edited. */
            game.galaxy.systems[game.current].market.politics=12u;
            game.buy_price[ST_GOOD_WATER]=game.sell_price[ST_GOOD_WATER]=25u;
            if(sell){game.cargo[ST_GOOD_WATER]=2u;game.cost_basis[ST_GOOD_WATER]=50u;}
            else s->opponent.cargo[ST_GOOD_WATER]=2u;
            game.encounter.active=1u;
            game.encounter.kind=s->opponent.kind=ST_ENC_TRADER;
            s->hostile=0u;s->difficulty=game.difficulty;
            s->opponent.ship.ship_type=ST_SHIP_GNAT;
            s->opponent.ship.hull=s->opponent.ship.max_hull=100u;
            s->player.hull=s->player.max_hull=game.hull;
            memset(s->opponent.gadget,-1,sizeof(s->opponent.gadget));
            memset(s->opponent.ship.weapon,-1,sizeof(s->opponent.ship.weapon));
            memset(s->opponent.ship.shield,-1,sizeof(s->opponent.ship.shield));
            game.encounter.orbit_offer=st_game_choose_orbit_offer(&game,0u);
            if(game.encounter.orbit_offer!=action ||
               st_game_encounter_quote(&game,action,ST_GOOD_WATER)!=30u)return 1;
            if(meltdown){
                STGame trial;
                game.cargo_quests.locations[ST_REACTOR_OFFER]=ST_EVENT_NO_LOCATION;
                game.cargo_quests.reactor=ST_REACTOR_MELTDOWN;
                game.cargo_quests.arrival_pending=game.encounter.arrival_pending=1u;
                game.cargo_quests.notice=ST_CARGO_NOTICE_NONE;
                game.services.escape_pod=game.services.insurance=0u;
                trial=game;
                if(st_game_encounter_action(&trial,ST_ENC_ACTION_IGNORE)!=ST_ENC_OUTCOME_ADVANCED ||
                   trial.encounter.active || !trial.game_over ||
                   trial.cargo_quests.notice!=ST_CARGO_NOTICE_MELTDOWN)return 1;
            }
            game.credits=credits;
            if(st_game_choose_orbit_offer(&game,0u)!=action ||
               st_game_encounter_trade_limit(&game,action,ST_GOOD_WATER)!=
               (sell?2u:credits<30u?0u:credits==30u?1u:2u))return 1;
        }else{
            game.credits=2000UL+bank;
            if(!st_career_copy_name(game.commander_name,"FAMILY CAPTAIN"))return 1;
        }
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        st_ach_observe(&achievement,&game);
        memcpy(achievement.acknowledged,achievement.profile,ST_ACH_MASK_BYTES);
#endif
        for(i=0u;i<2u;i++){
#ifdef ST_ACHIEVEMENT_SAVE_LAB
            if(!st_save_store_achievement_slots(ram,&game,&scores,&achievement))return 1;
#else
            if(!st_save_store_profile_slots(ram,&game,&scores))return 1;
#endif
        }
        if(!st_save_load_slots(&restored,ram) || memcmp(&game,&restored,sizeof(game)) ||
           !st_save_slot_valid(ram,0) || !st_save_slot_valid(ram+ST_SAVE_SLOT_BYTES,0))return 1;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        if(!st_save_load_achievements(&decoded,ram) || !st_ach_equal(&achievement,&decoded))return 1;
#endif
        if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
    }
    return 0;
}
#endif
