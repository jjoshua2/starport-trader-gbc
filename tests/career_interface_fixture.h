/* Real current-codec history for dense career interface regressions.
 * Endings, NG score insertion, unlocks and dispatch selection use the public
 * APIs. No serialized fields or live cartridge memory are patched.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_CAREER_INTERFACE_FIXTURE_H
#define ST_TEST_CAREER_INTERFACE_FIXTURE_H
#ifdef ST_ACHIEVEMENT_SAVE_LAB
#include "terminal_save_fixture.h"
#include "achievement_legacy.h"
#include "scenario_rules.h"

static uint8_t st_test_interface_save(uint8_t *ram,STGame *g,STHighScores *scores,STAchievementState *ach){
    STGame restored;
    st_ach_observe(ach,g);memcpy(ach->acknowledged,ach->profile,ST_ACH_MASK_BYTES);
    return st_save_store_achievement_slots(ram,g,scores,ach) &&
        st_save_load_slots(&restored,ram) && !memcmp(g,&restored,sizeof(*g));
}

static int st_test_career_interface_command(int argc,char **argv){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0},run,count,mode,scenario,budget;
    STGame g;STHighScores scores,ignored;
    STAchievementState ach={0},candidate;
    STProfileProgress progress;
    const char *kind;
    static const char *const names[]={"ABCDEFGHIJKLMNOPQRST","UVWXYZ0123456789ABCD","ZYXWVUTSRQPONMLKJIHG"};
    if(argc!=2 || strncmp(argv[1],"--career-interface-",19u))return -1;
    kind=argv[1]+19u;
    if(!strcmp(kind,"state")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram))return 1;
        return st_test_terminal_state(ram);
    }
    if(strcmp(kind,"history") && strcmp(kind,"partial") && strcmp(kind,"full") && strcmp(kind,"rules") && strcmp(kind,"legacy-full"))return 1;
    st_scores_clear(&scores);st_scores_clear(&ignored);
    /* Five genuine Classic Moon results unlock the complete budget. Each
     * begins with an active checkpoint, so the encoder sees a new ending. */
    for(run=0u;run<(!strcmp(kind,"legacy-full")?1u:5u);run++){
        char name[21];sprintf(name,"ARCHIVE CAPTAIN %u",(unsigned)(run+1u));
        if(!st_ach_prepare_career(&ach,&candidate,run,0u,0u,0u,20u,83837UL+run) ||
           !st_game_new(&g,83837UL+run,0u) ||
           !st_career_copy_name(g.commander_name,!strcmp(kind,"legacy-full")?names[0]:name) ||
           !st_ach_capture_start(&candidate,&g,20u))return 1;
        ach=candidate;
        /* Prior-earned merchant evidence is the same bounded fixture
         * precondition as achievement_core_rom, not a fabricated contract. */
        if(!strcmp(kind,"legacy-full"))st_ach_record(&ach,ST_ACH_MERCHANT);
        if(!st_test_interface_save(ram,&g,&scores,&ach) || !st_test_terminal_moon(&g) ||
           !st_career_finish(&g,&scores,ST_CAREER_CHARTERED) ||
           !st_test_interface_save(ram,&g,&scores,&ach) ||
           !st_save_load_progress_slots(&progress,ram) || progress.moon_victories!=run+1u)return 1;
    }
    if(!strcmp(kind,"legacy-full")){
        uint32_t seed;
        for(seed=97002UL;seed<97200UL;seed++){
            if(!st_ach_prepare_career(&ach,&candidate,1u,0u,0u,0u,21u,seed) ||
               !st_game_new_commander_budget(&g,seed,0u,6u,5u,5u,5u,21u) ||
               !st_career_copy_name(g.commander_name,"DISPATCH CAPTAIN") ||
               !st_ach_capture_start(&candidate,&g,21u))return 1;
            if(st_legacy_offer(&candidate,&g,ram) && st_legacy_delivery(&candidate.assignment) &&
               st_travel_distance(&g.galaxy.systems[g.current],&g.galaxy.systems[candidate.assignment.target])<=g.fuel/2u)break;
        }
        if(seed==97200UL || strlen(candidate.assignment.name)!=20u || candidate.assignment.read)return 1;
        ach=candidate;
        g.preferences|=ST_PREF_IGNORE_POLICE|ST_PREF_IGNORE_PIRATES|ST_PREF_IGNORE_TRADERS|ST_PREF_IGNORE_ORBIT;
        if(!st_test_interface_save(ram,&g,&scores,&ach))return 1;
    }else{
        if(!strcmp(kind,"rules")){
            /* Discovery is published by actual accepted Hard+ starts. The
             * prior Experiment accomplishment is the same explicit fact
             * boundary as the existing core fixture's briefing gallery. */
            for(run=0u;run<3u;run++){
                uint32_t seed=99100UL+run;
                scenario=st_ach_discovery_offer(&ach,5u,seed);
                if(!st_ach_prepare_career(&ach,&candidate,5u,2u,scenario,3u,20u,seed) ||
                   !st_game_new_commander_scenario(&g,seed,3u,5u,5u,5u,5u,20u,scenario) ||
                   !st_career_copy_name(g.commander_name,"RULE PREVIEW CAPTAIN") ||
                   !st_ach_capture_start(&candidate,&g,20u))return 1;
                ach=candidate;st_ach_record(&ach,ST_ACH_EXPERIMENT);
                if(!st_test_interface_save(ram,&g,&scores,&ach))return 1;
            }
            if(st_ach_available_scenarios(&ach,5u)!=15u)return 1;
        }
        count=!strcmp(kind,"full")?3u:!strcmp(kind,"partial")?1u:0u;
        for(run=0u;run<count;run++){
            uint32_t seed=98201UL+run;
            mode=run==1u?2u:run==2u?3u:0u;budget=21u+2u*run;
            scenario=mode==2u?st_ach_discovery_offer(&ach,progress.moon_victories,seed):0u;
            if(!st_ach_prepare_career(&ach,&candidate,progress.moon_victories,mode,scenario,2u+run,budget,seed) ||
               !st_game_new_commander_scenario(&g,seed,2u+run,budget-15u,5u,5u,5u,budget,
                    st_scenario_engine_rule(mode,scenario)) ||
               !st_career_copy_name(g.commander_name,names[run]) ||
               !st_ach_capture_start(&candidate,&g,budget))return 1;
            ach=candidate;
            /* Valid five-digit elapsed days exercise the full data width. */
            g.days=run?65535u:12345u;
            if(!st_test_interface_save(ram,&g,&scores,&ach))return 1;
            if(run==1u){
                if(!st_test_terminal_defeat(&g) || st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK)!=ST_ENC_OUTCOME_DESTROYED ||
                   !st_career_finish(&g,&ignored,ST_CAREER_DEFEAT))return 1;
            }else if(run==2u){
                if(!st_test_terminal_moon(&g) || !st_career_finish(&g,&ignored,ST_CAREER_CHARTERED))return 1;
            }else if(!st_career_finish(&g,&ignored,ST_CAREER_RETIRED))return 1;
            if(!st_test_interface_save(ram,&g,&scores,&ach))return 1;
        }
        {STNGScores ng;uint8_t n=0u;
         if(!st_save_load_ng_scores(&ng,ram))return 1;
         for(run=0u;run<ST_SCORE_HIGHSCORES;run++)n+=ng.entries[run].score.name[0]!=0;
         if(n!=count)return 1;}
    }
    if(!st_test_interface_save(ram,&g,&scores,&ach) || fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
    /* Other populated profiles make unintended cross-family writes visible. */
    for(run=1u;run<ST_SAVE_RAM_BANKS;run++){
        memset(ram,0,sizeof(ram));memset(&ach,0,sizeof(ach));st_scores_clear(&scores);
        if(!st_game_new(&g,88001UL+run,2u) || !st_career_copy_name(g.commander_name,"OTHER FAMILY") ||
           !st_ach_capture_start(&ach,&g,20u) || !st_test_interface_save(ram,&g,&scores,&ach) ||
           fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
    }
    return 0;
}
#endif
#endif
