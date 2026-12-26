/* Current-codec terminal-save fixtures and read-only native observations.
 * The cartridge executes the ending; fixtures never contain a staged result.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_TERMINAL_SAVE_FIXTURE_H
#define ST_TEST_TERMINAL_SAVE_FIXTURE_H
#include "career.h"
#include "campaign.h"
#include "save_codec.h"
#include <stdio.h>
#include <string.h>

static uint8_t st_test_terminal_moon(STGame *g){
    uint8_t i;
    g->credits=600000UL;
    for(i=0u;i<ST_CAMPAIGN_LOCATIONS;i++){
        g->current=g->campaign.locations[i];
        if(g->current>=ST_SYSTEMS)continue;
        st_game_quotes(g);
        if(st_campaign_event(g)!=ST_EVENT_MOON_SALE)continue;
        if(st_campaign_accept(g)!=ST_TRADE_OK)return 0u;
        g->current=ST_EVENT_UTOPIA;
        st_game_mark_visited(g,g->current);
        st_game_quotes(g);
        return st_campaign_event(g)==ST_EVENT_MOON_CLAIM;
    }
    return 0u;
}

static uint8_t st_test_terminal_defeat(STGame *g){
    STEncounterSession *s=&g->encounter.session;
    STGame trial;
    unsigned seed;
    /* Same legal one-round fatal contact as the native combat regression.
     * Select its RNG through the real combat engine; the ROM must execute
     * the lethal round, pending-defeat transition and career finish. */
    g->hull=1u;g->services.escape_pod=0u;g->services.insurance=0u;
    g->encounter.active=1u;g->encounter.kind=ST_ENC_PIRATE;
    s->hostile=1u;s->difficulty=g->difficulty;
    s->opponent.kind=ST_ENC_PIRATE;s->opponent.ship.ship_type=8u;
    s->opponent.ship.max_hull=st_shiptypes[8].hull_strength;
    s->opponent.ship.hull=s->opponent.ship.max_hull;
    s->opponent.ship.ship_size=st_shiptypes[8].size;
    s->opponent.ship.pilot=10u;s->opponent.ship.fighter=7u;s->opponent.ship.engineer=1u;
    memset(s->opponent.ship.weapon,-1,sizeof(s->opponent.ship.weapon));
    memset(s->opponent.ship.shield,-1,sizeof(s->opponent.ship.shield));
    memset(s->opponent.gadget,-1,sizeof(s->opponent.gadget));
    s->opponent.ship.weapon[0]=2;
    s->opponent.ship.shield[0]=2;s->opponent.ship.shield_strength[0]=350u;
    s->player.ship_type=g->ship_type;s->player.ship_size=st_shiptypes[g->ship_type].size;
    s->player.max_hull=st_game_hull_max(g);s->player.hull=g->hull;
    s->player.pilot=1u;s->player.fighter=5u;s->player.engineer=1u;
    memcpy(s->player.weapon,g->weapon,sizeof(g->weapon));
    memcpy(s->player.shield,g->shield,sizeof(g->shield));
    memcpy(s->player.shield_strength,g->shield_strength,sizeof(g->shield_strength));
    for(seed=1u;seed<10000u;seed++){
        g->galaxy.rng_state=seed;trial=*g;
        if(st_game_encounter_action(&trial,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_DESTROYED &&
           !trial.encounter.active && trial.game_over==ST_CAREER_PENDING_DEFEAT && !trial.hull)return 1u;
    }
    return 0u;
}

static void st_test_terminal_hex(const uint8_t *bytes,unsigned length){
    unsigned i;
    putchar('"');for(i=0u;i<length;i++)printf("%02x",bytes[i]);putchar('"');
}

static void st_test_terminal_scores(const STHighScores *scores){
    unsigned i;
    putchar('[');
    for(i=0u;i<ST_SCORE_HIGHSCORES;i++){
        const STHighScore *s=&scores->entries[i];
        if(i)putchar(',');
        printf("{\"name\":");st_test_terminal_hex((const uint8_t *)s->name,sizeof(s->name));
        printf(",\"ending\":%u,\"difficulty\":%u,\"days\":%u,\"worth\":%ld}",
            (unsigned)s->ending,(unsigned)s->difficulty,(unsigned)s->days,(long)s->worth);
    }
    putchar(']');
}

static int st_test_terminal_state(const uint8_t *ram){
    STGame g;
    STHighScores scores;
    STProfileProgress progress;
    uint32_t hash=2166136261UL;
    const uint8_t *bytes=(const uint8_t *)&g;
    unsigned i;
    if(!st_save_load_slots(&g,ram) || !st_save_load_scores_slots(&scores,ram) ||
       !st_save_load_progress_slots(&progress,ram))return 1;
    for(i=0u;i<sizeof(g);i++)hash=(hash^bytes[i])*16777619UL;
    printf("{\"status\":%u,\"ending\":%u,\"difficulty\":%u,\"game_hash\":%lu,"
           "\"completed\":%u,\"endings\":%u,\"moon_wins\":%u,\"legacy\":%u,\"best\":%u,\"wins_by_level\":[",
        (unsigned)st_save_status_slots(ram),(unsigned)g.game_over,(unsigned)g.difficulty,(unsigned long)hash,
        (unsigned)progress.completed,(unsigned)progress.endings,(unsigned)progress.moon_victories,
        (unsigned)progress.legacy_count,(unsigned)st_save_result_best(ram));
    for(i=0u;i<ST_DIFFICULTIES;i++)printf("%s%u",i?",":"",(unsigned)progress.wins_by_level[i]);
    printf("],\"lifetime\":");st_test_terminal_hex(g.lifetime,sizeof(g.lifetime));
    printf(",\"scores\":");st_test_terminal_scores(&scores);
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    {
        STAchievementState state;
        STNGScores ng;
        if(!st_save_load_achievements(&state,ram) || !st_save_load_ng_scores(&ng,ram))return 1;
        printf(",\"profile\":");st_test_terminal_hex(state.profile,sizeof(state.profile));
        printf(",\"career\":");st_test_terminal_hex(state.career,sizeof(state.career));
        printf(",\"new_awards\":");st_test_terminal_hex(state.new_this_career,sizeof(state.new_this_career));
        printf(",\"acknowledged\":");st_test_terminal_hex(state.acknowledged,sizeof(state.acknowledged));
        printf(",\"mode\":%u,\"budget\":%u,\"ng_scores\":[",(unsigned)state.mode,(unsigned)state.starting_budget);
        for(i=0u;i<ST_SCORE_HIGHSCORES;i++){
            const STNGScore *n=&ng.entries[i];
            if(i)putchar(',');
            printf("{\"name\":");st_test_terminal_hex((const uint8_t *)n->score.name,sizeof(n->score.name));
            printf(",\"ending\":%u,\"difficulty\":%u,\"days\":%u,\"worth\":%ld,\"budget\":%u,\"mode\":%u,\"scenario\":%u}",
                (unsigned)n->score.ending,(unsigned)n->score.difficulty,(unsigned)n->score.days,(long)n->score.worth,
                (unsigned)n->budget,(unsigned)n->mode,(unsigned)n->scenario);
        }
        putchar(']');
    }
#endif
    puts("}");return 0;
}

/* Return -1 for another planner command. Every fixture is encoded and
 * round-tripped with the current codec, including the integrated trailer. */
static int st_test_terminal_command(int argc,char **argv){
    uint8_t ram[ST_SAVE_RAM_BANK_BYTES]={0};
    STGame game,restored;
    STHighScores scores;
    unsigned i;
    uint8_t moon,defeat,bonus;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    STAchievementState achievement={0},candidate;
#endif
    if(argc!=2 || strncmp(argv[1],"--terminal-",11u))return -1;
    if(!strcmp(argv[1],"--terminal-state")){
        if(fread(ram,1,sizeof(ram),stdin)!=sizeof(ram))return 1;
        return st_test_terminal_state(ram);
    }
    moon=(uint8_t)(!strcmp(argv[1],"--terminal-moon") || !strcmp(argv[1],"--terminal-moon-ng"));
    defeat=(uint8_t)(!strcmp(argv[1],"--terminal-defeat") || !strcmp(argv[1],"--terminal-rescue"));
    bonus=(uint8_t)!strcmp(argv[1],"--terminal-moon-ng");
    if(!moon && !defeat && strcmp(argv[1],"--terminal-retirement"))return 1;
    st_scores_clear(&scores);
#ifdef ST_ACHIEVEMENT_SAVE_LAB
    if(bonus){
        /* Earn the unlock with a real prior moon result. Strict accepted
         * setup then creates a 21-point career; no fabricated NG flags. */
        if(!st_game_new(&game,83837UL,0u) || !st_ach_capture_start(&achievement,&game,20u) ||
           !st_test_terminal_moon(&game) || !st_career_finish(&game,&scores,ST_CAREER_CHARTERED))return 1;
        st_ach_observe(&achievement,&game);
        if(!st_save_store_achievement_slots(ram,&game,&scores,&achievement) ||
           !st_ach_prepare_career(&achievement,&candidate,1u,0u,0u,2u,21u,83837UL) ||
           !st_game_new_commander_scenario(&game,83837UL,2u,6u,5u,5u,5u,21u,0u) ||
           !st_ach_capture_start(&candidate,&game,21u))return 1;
        achievement=candidate;
    }else{
        if(!st_game_new(&game,83837UL,2u) ||
           !st_ach_capture_start(&achievement,&game,20u))return 1;
    }
#else
    if(bonus || !st_game_new(&game,83837UL,2u))return 1;
#endif
    if(!st_career_copy_name(game.commander_name,bonus?"BONUS CAPTAIN":"TERMINAL CAPTAIN"))return 1;
    if((moon && !st_test_terminal_moon(&game)) || (defeat && !st_test_terminal_defeat(&game)))return 1;
    if(!strcmp(argv[1],"--terminal-rescue"))game.services.escape_pod=1u;
    /* Keep two real valid copies before injecting the write fault. The
     * failed inactive copy may change; the newer committed copy may not. */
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
    /* Other populated family banks make accidental cross-slot changes
     * observable without mutating the cartridge image in Python. */
    for(i=1u;i<ST_SAVE_RAM_BANKS;i++){
        memset(ram,0,sizeof(ram));st_scores_clear(&scores);
        if(!st_game_new(&game,83837UL+i,2u))return 1;
        game.credits=2000UL+i;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
        memset(&achievement,0,sizeof(achievement));
        if(!st_ach_capture_start(&achievement,&game,20u) ||
           !st_save_store_achievement_slots(ram,&game,&scores,&achievement))return 1;
#else
        if(!st_save_store_profile_slots(ram,&game,&scores))return 1;
#endif
        if(fwrite(ram,1,sizeof(ram),stdout)!=sizeof(ram))return 1;
    }
    return 0;
}
#endif
