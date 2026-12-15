/* Packed host fixture for the integrated cartridge's actual save schema.
 * No header rewriting or runtime game-memory injection. The ordinary
 * career planner shares the identical nine-quest fixture initializer.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include "achievement_legacy.h"
#include "career.h"
#include "map_projection.h"
#include "quest_log_fixture.h"
#include "showroom_fixture.h"
#include "terminal_save_fixture.h"
#include "initial_save_fixture.h"
#include "training_save_fixture.h"
#include "orbital_confirm_fixture.h"
#include "quest_identity_fixture.h"
#include "average_prices_fixture.h"
#include "title_captain_fixture.h"
#include "departure_guidance_fixture.h"
#include "quest_navigator_fixture.h"
#include "equipment_manage_fixture.h"
#include "service_availability_fixture.h"
#include "campaign_availability_fixture.h"
#include "encounter_guidance_fixture.h"
#include "voyage_risk_fixture.h"
#include "ship_disclosure_fixture.h"
#include "mercenary_preview_fixture.h"
#include "bounty_feedback_fixture.h"
#include "tracked_names_fixture.h"
#include "career_interface_fixture.h"
#include "commerce_objectives_fixture.h"
#include <stdio.h>
#include <string.h>

static STAchievementState achievement;
/* This standalone fixture owns its decoded profile, rather than linking
 * the live cartridge controller. Use the same public legacy predicate. */
uint8_t st_ach_live_legacy_target(const STGame *g,uint8_t *report){
    (void)g;
    return achievement.assignment.read?st_legacy_target(&achievement.assignment,report):ST_SYSTEMS;
}

int main(int argc,char **argv){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0};
    STGame game,restored;
    STHighScores scores;
    uint16_t endian=1u;
    unsigned i;
    if(*(const uint8_t *)&endian!=1u || argc!=2)return 1;
    { int result=st_test_quest_identity_command(argc,argv,&achievement);if(result>=0)return result; }
    { int result=st_test_terminal_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_initial_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_training_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_orbital_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_average_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_title_captain_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_departure_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_quest_navigator_command(argc,argv,&achievement);if(result>=0)return result; }
    { int result=st_test_equipment_manage_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_service_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_campaign_availability_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_encounter_guidance_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_voyage_risk_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_ship_disclosure_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_mercenary_preview_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_bounty_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_tracked_names_command(argc,argv,&achievement);if(result>=0)return result; }
    { int result=st_test_career_interface_command(argc,argv);if(result>=0)return result; }
    { int result=st_test_commerce_command(argc,argv);if(result>=0)return result; }
    uint8_t dock=!strncmp(argv[1],"--dock-tech-",12u) &&
        argv[1][12]>='0' && argv[1][12]<='7' && !argv[1][13];
    if(dock || !strcmp(argv[1],"--campaign-quest-overflow") || !strcmp(argv[1],"--campaign-quest-overflow10") ||
       !strcmp(argv[1],"--ship-quote-clean") || !strcmp(argv[1],"--equipment-overview") ||
       !strcmp(argv[1],"--ship-transfer-two") || !strcmp(argv[1],"--ship-transfer-three")){
        if(!st_game_new(&game,83837UL,2u) ||
           !st_ach_capture_start(&achievement,&game,20u))return 1;
        if(dock){
            uint8_t tech=(uint8_t)(argv[1][12]-'0'),world;
            for(world=0u;world<ST_SYSTEMS;world++)
                if(game.galaxy.systems[world].market.tech==tech)break;
            if(world>=ST_SYSTEMS)return 1;
            game.current=world;
            st_game_mark_visited(&game,world);
            st_game_quotes(&game);
        }else if(!strcmp(argv[1],"--ship-transfer-two") || !strcmp(argv[1],"--ship-transfer-three")){
            if(!st_test_ship_transfer_fixture(&game,!strcmp(argv[1],"--ship-transfer-two")?2u:3u))return 1;
            /* The helper really purchased this hull before earning Og's
             * rewards. Record that accepted ship event through the same
             * observer used by ST_ACH_ACT_SHIP, then acknowledge it below. */
            st_ach_ship(&achievement,game.ship_type);
        }else if(!strcmp(argv[1],"--ship-quote-clean") || !strcmp(argv[1],"--equipment-overview")){
            if(!st_test_showroom_fixture(&game,(uint8_t)!strcmp(argv[1],"--equipment-overview")))return 1;
        }else if(!st_test_quest_overflow(&game,(uint8_t)!strcmp(argv[1],"--campaign-quest-overflow10")))return 1;
        st_ach_observe(&achievement,&game);
        /* Fixture accomplishments have already been acknowledged. This
         * navigation test must never acknowledge or save a new award. */
        memcpy(achievement.acknowledged,achievement.profile,ST_ACH_MASK_BYTES);
        st_scores_clear(&scores);
        if(!st_save_store_achievement_slots(ram,&game,&scores,&achievement) ||
           !st_save_load_slots(&restored,ram) || memcmp(&game,&restored,sizeof(game)))return 1;
        if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
        memset(ram,0,sizeof(ram));
        for(i=1u;i<ST_SAVE_RAM_BANKS;i++)if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
        return 0;
    }
    if((strcmp(argv[1],"--quest-coordinates") && strcmp(argv[1],"--ship-transfer-state")) ||
       fread(ram,1,sizeof(ram),stdin)!=sizeof(ram) ||
       !st_save_recover_achievements(&game,&achievement,ram))return 1;
    if(!strcmp(argv[1],"--ship-transfer-state")){st_test_ship_transfer_state(&game);return 0;}
    {
        uint8_t worlds[ST_MAP_QUEST_MAX],n=st_map_quest_targets(&game,worlds);
        printf("HOME %u %u\n",(unsigned)game.galaxy.systems[game.current].x,
               (unsigned)game.galaxy.systems[game.current].y);
        for(i=0u;i<n;i++){
            const STSystem *s=&game.galaxy.systems[worlds[i]];
            printf("%s %u %u\n",st_system_names[worlds[i]],(unsigned)s->x,(unsigned)s->y);
        }
    }
    return 0;
}
