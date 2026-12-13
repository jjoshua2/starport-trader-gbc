/* First-checkpoint fixtures and read-only current-codec observations.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_INITIAL_SAVE_FIXTURE_H
#define ST_TEST_INITIAL_SAVE_FIXTURE_H
#include "terminal_save_fixture.h"
#include "service_quote.h"

static int st_test_initial_state(const uint8_t *ram){
    STGame g;
    STProfileProgress progress;
    uint32_t sequence=0u,next=0u,galaxy_hash=2166136261UL;
    unsigned position;
    uint8_t index=0u,i,status=st_save_status_slots(ram);
    printf("{\"status\":%u,\"slot_bytes\":%u,\"game_bytes\":%u",
        (unsigned)status,(unsigned)ST_SAVE_SLOT_BYTES,(unsigned)sizeof(STGame));
    if(!status){puts("}");return 0;}
    if(!st_save_load_slots(&g,ram) || !st_save_load_progress_slots(&progress,ram))return 1;
    for(position=0u;position<offsetof(STGalaxy,rng_state);position++)
        galaxy_hash=(galaxy_hash^((const uint8_t *)&g.galaxy)[position])*16777619UL;
    if(!st_save_slot_valid(ram,&sequence))index=1u;
    else if(st_save_slot_valid(ram+ST_SAVE_SLOT_BYTES,&next) &&
            (uint32_t)(next-sequence)<0x80000000UL && next!=sequence)index=1u;
    printf(",\"state\":");if(st_test_terminal_state(ram))return 1;
    printf(",\"name\":");st_test_terminal_hex((const uint8_t *)g.commander_name,sizeof(g.commander_name));
    printf(",\"rng\":%lu,\"galaxy_hash\":%lu,\"skills\":[%u,%u,%u,%u],\"points\":%ld,\"credits\":%lu,\"days\":%u,\"current\":%u,"
           "\"preferences\":%u,\"leave_empty\":%u,\"combat_options\":%u,\"service_tips\":%u,\"bests\":[",
        (unsigned long)g.galaxy.rng_state,(unsigned long)galaxy_hash,(unsigned)g.commander_pilot,(unsigned)g.commander_fighter,
        (unsigned)g.commander_trader,(unsigned)g.commander_engineer,(long)st_career_points(&g),
        (unsigned long)g.credits,(unsigned)g.days,(unsigned)g.current,(unsigned)g.preferences,
        (unsigned)g.leave_empty,(unsigned)g.combat_options,(unsigned)g.career_extension[ST_SERVICE_TIP_BYTE]);
    for(i=0u;i<ST_DIFFICULTIES*ST_BEST_RULES;i++){
        const uint8_t *p=ram+ST_SAVE_BEST_OFFSET(index)+1u+4u*i;
        uint32_t value=(uint32_t)p[0]|((uint32_t)p[1]<<8u)|((uint32_t)p[2]<<16u)|((uint32_t)p[3]<<24u);
        printf("%s%lu",i?",":"",(unsigned long)value);
    }
    printf("],\"archive\":[");
    for(i=0u;i<progress.legacy_count;i++){
        STLegacyEntry entry;
        if(!st_save_load_legacy_entry(&entry,ram,i))return 1;
        if(i)putchar(',');
        printf("{\"name\":");st_test_terminal_hex((const uint8_t *)entry.name,sizeof(entry.name));
        printf(",\"ending\":%u,\"sequence\":%u,\"difficulty\":%u,\"days\":%u",
            (unsigned)entry.ending,(unsigned)entry.career_sequence,(unsigned)entry.difficulty,(unsigned)entry.days);
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        {
            STAchievementStory story;
            if(!st_save_load_achievement_story(&story,ram,i))return 1;
            printf(",\"facts\":");st_test_terminal_hex(story.facts,sizeof(story.facts));
            printf(",\"new_facts\":");st_test_terminal_hex(story.new_facts,sizeof(story.new_facts));
        }
#endif
        putchar('}');
    }
    puts("]}");return 0;
}

static int st_test_initial_command(int argc,char **argv){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0};
    STGame game,restored;
    STHighScores scores;
    uint8_t bank,i,empty,completed,bonus;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    STAchievementState achievement={0};
#endif
    if(argc!=2 || strncmp(argv[1],"--initial-",10u))return -1;
    if(!strcmp(argv[1],"--initial-state")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram))return 1;
        return st_test_initial_state(ram);
    }
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    if(!strcmp(argv[1],"--initial-moon-ready")){
        /* Begin with the cartridge's successfully published new captain.
         * Supply the same legitimate moon-purchase setup as the terminal
         * fixture, preserving its identity, galaxy, skills and NG+ rules.
         * The native cartridge must still claim the moon and finish it. */
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram) ||
           !st_save_load_slots(&game,ram) || !st_save_load_scores_slots(&scores,ram) ||
           !st_save_load_achievements(&achievement,ram) || game.game_over ||
           achievement.starting_budget!=21u || !st_test_terminal_moon(&game))return 1;
        st_ach_observe(&achievement,&game);
        memcpy(achievement.acknowledged,achievement.profile,ST_ACH_MASK_BYTES);
        if(!st_save_store_achievement_slots(ram,&game,&scores,&achievement) ||
           !st_save_load_slots(&restored,ram) || memcmp(&game,&restored,sizeof(game)))return 1;
        return fwrite(ram,1,sizeof(ram),stdout)==sizeof(ram)?0:1;
    }
#endif
    empty=(uint8_t)!strcmp(argv[1],"--initial-empty");
    completed=(uint8_t)!strcmp(argv[1],"--initial-completed");
    bonus=(uint8_t)!strcmp(argv[1],"--initial-bonus");
    if(!empty && !completed && !bonus && strcmp(argv[1],"--initial-active"))return 1;
#ifndef ST_ACHIEVEMENT_SAVE_LAB
    if(bonus)return 1;
#endif
    for(bank=0u;bank<ST_SAVE_RAM_BANKS;bank++){
        memset(ram,0,sizeof(ram));
        if(!bank && empty){
            if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
            continue;
        }
        st_scores_clear(&scores);
        if(!st_game_new(&game,83837UL+bank,(!bank && bonus)?0u:2u) ||
           !st_career_copy_name(game.commander_name,bank?"FAMILY CAPTAIN":"PRIOR CAPTAIN"))return 1;
        if(bank)game.credits=2000UL+bank;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        memset(&achievement,0,sizeof(achievement));
        if(!st_ach_capture_start(&achievement,&game,20u))return 1;
#endif
        if(!bank && !completed && !bonus){
            /* A genuine pending recommendation must not be shown before
             * the replacement's first commit. The accepted-action helper
             * is the same one used after three paid manual services. */
            for(i=0u;i<3u;i++)st_service_tip_note_manual(&game,ST_SERVICE_FUEL);
            if(!st_service_tip_pending(&game))return 1;
        }
        if(!bank && (completed || bonus)){
            if(bonus && !st_test_terminal_moon(&game))return 1;
            if(!st_career_finish(&game,&scores,bonus?ST_CAREER_CHARTERED:ST_CAREER_RETIRED))return 1;
        }
        for(i=0u;i<2u;i++){
#ifdef ST_ACHIEVEMENT_SAVE_LAB
            st_ach_observe(&achievement,&game);
            memcpy(achievement.acknowledged,achievement.profile,ST_ACH_MASK_BYTES);
            if(!st_save_store_achievement_slots(ram,&game,&scores,&achievement))return 1;
#else
            if(!st_save_store_profile_slots(ram,&game,&scores))return 1;
#endif
        }
        if(!st_save_load_slots(&restored,ram) || memcmp(&game,&restored,sizeof(game)) ||
           !st_save_slot_valid(ram,0) || !st_save_slot_valid(ram+ST_SAVE_SLOT_BYTES,0))return 1;
        if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
    }
    return 0;
}
#endif
