/* Career endings, ranking persistence and interrupted writes. */
#include "lifetime.h"
#include "career.h"
#include "campaign.h"
#include "boss_quests.h"
#include "cargo_quests.h"
#include "experiment.h"
#include "career_route.h"
#include "save_codec.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static STGame game, restored;
static STHighScores scores, rankings;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];


static void check_result(uint8_t level,uint32_t credits,uint8_t ending,uint8_t expected){
    static uint8_t snapshot[ST_SAVE_RAM_BANK_BYTES];
    STProfileProgress progress;
    assert(st_game_new(&game,117UL,level));
    game.credits=credits;
    if(ending==ST_CAREER_DEFEAT){game.hull=0u;game.game_over=ST_CAREER_PENDING_DEFEAT;}
    st_save_store_slots(ram,&game);
    assert(st_save_result_best(ram)==ST_BEST_NONE);
    assert(st_save_load_progress_slots(&progress,ram));
    uint16_t count=progress.completed;
    assert(st_career_finish(&game,&scores,ending));
    st_save_store_profile_slots(ram,&game,&scores);
    memcpy(snapshot,ram,sizeof(ram));
    assert(st_save_result_best(ram)==expected);
    assert(st_save_load_slots(&restored,ram));
    assert(st_save_result_best(ram)==expected && !memcmp(snapshot,ram,sizeof(ram)));
    st_save_store_slots(ram,&restored);
    assert(st_save_result_best(ram)==expected);
    assert(st_save_load_progress_slots(&progress,ram) && progress.completed==count+1u);
}
static void test_personal_bests(void){
    memset(ram,0,sizeof(ram));st_scores_clear(&scores);
    assert(st_save_result_best(ram)==ST_BEST_NONE);
    check_result(2u,500000u,ST_CAREER_DEFEAT,ST_BEST_NONE);
    check_result(2u,10000u,ST_CAREER_RETIRED,ST_BEST_FIRST);
    check_result(2u,10000u,ST_CAREER_RETIRED,ST_BEST_TIED);
    check_result(2u,5000u,ST_CAREER_RETIRED,ST_BEST_NONE);
    check_result(2u,20000u,ST_CAREER_RETIRED,ST_BEST_NEW);
    check_result(2u,500000u,ST_CAREER_DEFEAT,ST_BEST_NONE);
    check_result(3u,600000u,ST_CAREER_RETIRED,ST_BEST_FIRST);
    check_result(3u,700000u,ST_CAREER_RETIRED,ST_BEST_NEW);
    check_result(3u,800000u,ST_CAREER_RETIRED,ST_BEST_NEW);
    /* All three ranking positions now belong to Hard. */
    assert(scores.entries[2].difficulty==3u);
    check_result(2u,20000u,ST_CAREER_RETIRED,ST_BEST_TIED);
    /* Tear the new best. Retry from the older active copy and compare again. */
    assert(st_game_new(&game,117UL,2u));game.credits=30000u;
    st_save_store_slots(ram,&game);
    assert(st_career_finish(&game,&scores,ST_CAREER_RETIRED));
    st_save_store_profile_slots(ram,&game,&scores);
    assert(st_save_result_best(ram)==ST_BEST_NEW);
    uint32_t a,b;
    assert(st_save_slot_valid(ram,&a) && st_save_slot_valid(ram+ST_SAVE_SLOT_BYTES,&b));
    ram[ST_SAVE_BEST_OFFSET((b>a))]^=1u;
    assert(st_save_result_best(ram)==ST_BEST_NONE);
    assert(st_save_load_slots(&restored,ram) && !restored.game_over);
    st_save_store_profile_slots(ram,&game,&scores);
    assert(st_save_result_best(ram)==ST_BEST_NEW);
    puts("PASS: per-level personal scores, ties, defeats, replacement, rollback and read-only results");
}
static void test_preview_charter(void){
    int32_t worth;
    STHighScore entry={"COMMANDER",ST_SCORE_MOON,2u,173u,0};
    memset(ram,0,sizeof(ram));
    st_scores_clear(&scores);
    assert(st_game_new(&game,83837UL,2u));
    game.credits=ST_TEST_RETIREMENT_TARGET+1234u;
    assert(!st_career_finish(&game,&scores,ST_CAREER_CHARTERED));
    assert(game.credits==ST_TEST_RETIREMENT_TARGET+1234u && !game.game_over);
    assert(!scores.entries[0].name[0]);

    /* Simulate a charter completed in the expanded preview. */
    worth=st_career_worth(&game);
    game.days=entry.days;
    game.credits=1234u;
    game.game_over=ST_CAREER_CHARTERED;
    assert(st_career_worth(&game)==worth);
    entry.worth=worth;
    assert(st_scores_insert(&scores,&entry)==0);
    assert(!st_career_finish(&game,&scores,ST_CAREER_CHARTERED));
    assert(!st_career_finish(&game,&scores,ST_CAREER_RETIRED));
    assert(scores.entries[0].ending==ST_SCORE_MOON && !scores.entries[1].name[0]);
    assert(st_career_points(&game)==st_career_entry_points(&scores.entries[0]));

    st_save_store_profile_slots(ram,&game,&scores);
    assert(st_save_load_slots(&restored,ram));
    assert(restored.game_over==ST_CAREER_CHARTERED && restored.credits==1234u);
    assert(st_save_load_scores_slots(&rankings,ram));
    assert(rankings.entries[0].ending==ST_SCORE_MOON && rankings.entries[0].worth==worth);
    assert(st_career_points(&restored)==st_career_entry_points(&rankings.entries[0]));
}

static void test_trade_and_retire(void){
    unsigned voyage;
    st_scores_clear(&scores);
    assert(st_game_new(&game,83837UL,0u));
    assert(game.credits==1000u);
    /* Probe real routes on discarded copies to choose each trade. No quote or
     * balance changes bypass gameplay APIs in the career that retires. */
    for(voyage=0u;voyage<500u && game.credits<ST_TEST_RETIREMENT_TARGET;voyage++){
        STTestTradeRoute route;
        assert(st_test_plan_trade(&game,&route));
        assert(st_test_trade_route(&game,&route));
    }
    if(game.credits<ST_TEST_RETIREMENT_TARGET)
        fprintf(stderr,"Retirement replay ended with %lu credits after %u voyages at %u\n",
                (unsigned long)game.credits,voyage,(unsigned)game.current);
    assert(game.credits>=ST_TEST_RETIREMENT_TARGET);
    assert(st_career_finish(&game,&scores,ST_CAREER_RETIRED));
    assert(scores.entries[0].ending==ST_SCORE_RETIRED);
    printf("PASS: earned at least 500,000 credits through %u trading voyages and retired\n",voyage);
}

static void test_permanent_progress(void){
    STProfileProgress progress;
    uint8_t i;
    memset(ram,0,sizeof(ram));
    assert(!st_save_load_progress_slots(&progress,ram));
    assert(!progress.completed && !progress.endings && !progress.unlock_flags);
    assert(st_game_new(&game,117UL,2u));
    st_scores_clear(&scores);
    st_save_store_slots(ram,&game);
    assert(st_save_load_progress_slots(&progress,ram) && !progress.completed);
    for(i=0u;i<4u;i++){
        assert(st_career_finish(&game,&scores,ST_CAREER_RETIRED));
        st_save_store_profile_slots(ram,&game,&scores);
        assert(st_save_load_progress_slots(&progress,ram) &&
               progress.completed==i+1u && progress.endings==ST_PROFILE_RETIRED);
        st_save_store_profile_slots(ram,&game,&scores);
        assert(st_save_load_progress_slots(&progress,ram) && progress.completed==i+1u);
        assert(st_game_new(&game,118UL+i,2u));
        st_save_store_slots(ram,&game);
        assert(st_save_load_progress_slots(&progress,ram) && progress.completed==i+1u);
    }
    /* The fourth retirement counts even if the top-three ranking is full. */
    game.hull=0u;game.game_over=ST_CAREER_PENDING_DEFEAT;
    st_save_store_slots(ram,&game);
    assert(st_save_load_progress_slots(&progress,ram) && progress.completed==4u);
    assert(st_career_finish(&game,&scores,ST_CAREER_DEFEAT));
    st_save_store_profile_slots(ram,&game,&scores);
    assert(st_save_load_progress_slots(&progress,ram) && progress.completed==5u &&
           progress.endings==(ST_PROFILE_RETIRED|ST_PROFILE_DEFEAT));
    /* Last committed slot is 0: corrupt progress and roll back the result too. */
    {uint32_t a=0,b=0;uint8_t latest;
     assert(st_save_slot_valid(ram,&a) && st_save_slot_valid(ram+ST_SAVE_SLOT_BYTES,&b));
     latest=(uint8_t)(b>a);
     ram[ST_SAVE_PROGRESS_OFFSET(latest)]^=1u;
     assert(st_save_load_progress_slots(&progress,ram) && progress.completed==4u);
     assert(st_save_load_slots(&restored,ram) && restored.game_over==ST_CAREER_PENDING_DEFEAT);
    }
    st_save_store_profile_slots(ram,&game,&scores);
    assert(st_save_load_progress_slots(&progress,ram) && progress.completed==5u);
    assert(st_game_new(&game,155UL,2u));
    st_save_store_slots(ram,&game);
    /* Synthetic finished moon state, as in the result UI fixture. */
    game.game_over=ST_CAREER_CHARTERED;
    st_save_store_profile_slots(ram,&game,&scores);
    assert(st_save_load_progress_slots(&progress,ram) && progress.completed==6u &&
           progress.endings==(ST_PROFILE_RETIRED|ST_PROFILE_DEFEAT|ST_PROFILE_MOON));
    assert(!progress.unlock_flags);
    for(i=0u;i<sizeof(progress.wins_by_level);i++)assert(!progress.wins_by_level[i]);
    assert(st_game_new(&game,156UL,2u));
    for(i=0u;i<sizeof(game.career_extension);i++)assert(!game.career_extension[i]);
    game.career_extension[15]=0x42u;
    st_save_store_slots(ram,&game);
    assert(st_save_load_slots(&restored,ram) && restored.career_extension[15]==0x42u);
    assert(st_save_load_progress_slots(&progress,ram) && progress.completed==6u);
}
static void test_lifetime(void){
    STProfileProgress progress;
    uint16_t i;
    memset(ram,0,sizeof(ram));
    st_scores_clear(&scores);
    assert(st_game_new(&game,155UL,2u));
    memset(game.career_extension+3,0x5a,13u);
    game.cargo[ST_GOOD_WATER]=4u;
    game.cost_basis[ST_GOOD_WATER]=80u;
    game.sell_price[ST_GOOD_WATER]=40u;
    assert(st_game_sell(&game,ST_GOOD_WATER,0u)==ST_TRADE_NONE);
    assert(!st_lifetime_read(&game,ST_MARGIN));
    assert(st_game_sell(&game,ST_GOOD_WATER,2u)==ST_TRADE_OK);
    assert(st_lifetime_read(&game,ST_MARGIN)==40u);
    game.credits=ST_MAX_CREDITS-5u;
    assert(st_game_sell(&game,ST_GOOD_WATER,2u)==ST_TRADE_OK);
    assert(st_lifetime_read(&game,ST_MARGIN)==5u);
    st_lifetime_sale(&game,0u,80u);
    st_save_store_slots(ram,&game);
    assert(st_save_load_slots(&restored,ram));
    assert(st_lifetime_read(&restored,ST_MARGIN)==(uint32_t)-75);
    st_lifetime_sale(&game,0u,UINT32_MAX);
    assert(st_lifetime_read(&game,ST_MARGIN)==0x80000000UL);
    st_lifetime_sale(&game,UINT32_MAX,0u);
    st_lifetime_sale(&game,1u,0u);
    assert(st_lifetime_read(&game,ST_MARGIN)==INT32_MAX);
    memset(game.lifetime+ST_VOYAGES,255,6u);
    st_lifetime_increment(&game,ST_VOYAGES);
    st_lifetime_increment(&game,ST_SHIPS_BOUGHT);
    assert(st_lifetime_read(&game,ST_VOYAGES)==UINT32_MAX);
    assert(st_lifetime_read(&game,ST_SHIPS_BOUGHT)==UINT16_MAX);
    assert(st_lifetime_read(&game,ST_MARGIN)==INT32_MAX);

    for(i=3u;i<sizeof(game.career_extension);i++){
        assert(game.career_extension[i]==0x5a && restored.career_extension[i]==0x5a);
    }

    for(i=0u;i<256u;i++){
        game.game_over=0u;
        st_save_store_slots(ram,&game);
        game.campaign.moon_bought=1u;
        game.current=ST_EVENT_UTOPIA;
        assert(st_career_finish(&game,&scores,ST_CAREER_CHARTERED));
        st_save_store_profile_slots(ram,&game,&scores);
        st_save_store_profile_slots(ram,&game,&scores);
    }
    assert(st_save_load_progress_slots(&progress,ram));
    assert(progress.wins_by_level[2]==255u && progress.moon_victories==256u);
    assert(!progress.wins_by_level[1] && !progress.wins_by_level[3]);
}
static void test_names(void){
    char name[ST_SCORE_MAX_NAME+1u]="COMMANDER";
    assert(st_career_copy_name(name,"  ALPHA-1  ") && !strcmp(name,"ALPHA-1"));
    assert(st_career_name_valid(name) && !st_career_name_valid("   "));
    assert(!st_career_copy_name(name," ") && !strcmp(name,"ALPHA-1"));
    assert(!st_career_copy_name(name,"A\nB") && !strcmp(name,"ALPHA-1"));
    assert(st_career_copy_name(name,"ABCDEFGHIJKLMNOPQRST"));
    assert(st_career_name_valid(name) && strlen(name)==ST_SCORE_MAX_NAME);
    assert(!st_career_copy_name(name,"ABCDEFGHIJKLMNOPQRSTU"));
    assert(st_game_new(&game,121UL,2u));
    assert(!strcmp(game.commander_name,"COMMANDER") && !game.kills);
    assert(st_career_copy_name(game.commander_name,"ALPHA-1"));
    game.kills=12345UL;
    memset(ram,0,sizeof(ram));st_scores_clear(&scores);
    st_save_store_slots(ram,&game);
    assert(st_save_load_slots(&restored,ram) && !strcmp(restored.commander_name,"ALPHA-1") &&
           restored.kills==12345UL);
    assert(st_career_finish(&restored,&scores,ST_CAREER_RETIRED));
    st_save_store_profile_slots(ram,&restored,&scores);
    assert(st_game_new(&game,122UL,2u) && !game.kills);
    st_save_store_slots(ram,&game);
    assert(st_save_load_scores_slots(&rankings,ram) && !strcmp(rankings.entries[0].name,"ALPHA-1"));
}
static void test_captain_legacy(void){
    STProfileProgress progress;
    STLegacyEntry entry;
    uint8_t i,latest;
    uint32_t a,b;
    char name[]="VICTOR-0";
    memset(ram,0,sizeof(ram));st_scores_clear(&scores);
    assert(st_game_new(&game,117UL,2u));
    st_save_store_slots(ram,&game);
    assert(st_save_load_progress_slots(&progress,ram) && !progress.moon_victories && !progress.legacy_count);
    assert(st_career_finish(&game,&scores,ST_CAREER_RETIRED));
    st_save_store_profile_slots(ram,&game,&scores);
    assert(st_save_load_progress_slots(&progress,ram) && !progress.moon_victories && !progress.legacy_count);
    assert(!st_save_load_legacy_entry(&entry,ram,0u));
    assert(st_save_load_scores_slots(&rankings,ram) && rankings.entries[0].ending==ST_SCORE_RETIRED);
    for(i=0u;i<6u;i++){
        assert(st_game_new(&game,200UL+i,2u));
        name[7]=(char)('0'+i);
        assert(st_career_copy_name(game.commander_name,name));
        st_save_store_slots(ram,&game);
        game.campaign.moon_bought=1u;
        game.days=(uint16_t)(100u+i);game.reputation=(uint16_t)(300u+i);
        st_save_store_slots(ram,&game); /* Purchase alone is not victory. */
        assert(st_save_load_progress_slots(&progress,ram) && progress.moon_victories==i);
        game.current=ST_EVENT_UTOPIA;
        assert(st_career_finish(&game,&scores,ST_CAREER_CHARTERED));
        /* Exercise distinct end-state evidence, including failed/incomplete quests.
         * This is a codec fixture, not a quest playthrough: set synthetic quest
         * states after the real claim so competing Wild events cannot mask it. */
        if(i==1u){game.police_score=-30;game.wild.status=2u;}
        if(i==2u){game.police_score=25;game.monster_status=2u;game.dragonfly_status=7u;
            game.scarab_status=ST_SCARAB_SPENT;game.campaign_extra.invasion=ST_INVASION_COMPLETE;}
        if(i==3u){game.cargo_quests.reactor=ST_REACTOR_REWARD;game.campaign_extra.jarek=2u;
            game.experiment_status=ST_EX_USED;}
        if(i==4u){game.monster_status=1u;game.dragonfly_status=4u;game.scarab_status=ST_SCARAB_HUNT;
            game.campaign_extra.invasion=ST_INVASION_ACKNOWLEDGED;game.cargo_quests.reactor=ST_REACTOR_MELTDOWN;
            game.campaign_extra.jarek=1u;game.wild.status=1u;game.experiment_status=ST_EX_FAILED;}
        /* The previous, valid purchase save remains the rollback fixture. */
        st_save_store_profile_slots(ram,&game,&scores);
        assert(st_save_load_progress_slots(&progress,ram) && progress.moon_victories==i+1u &&
               progress.legacy_count==(i<ST_LEGACY_ENTRIES?i+1u:ST_LEGACY_ENTRIES));
        assert(st_save_load_legacy_entry(&entry,ram,0u) && !strcmp(entry.name,name) &&
               entry.ending==ST_SCORE_MOON && entry.world==ST_EVENT_UTOPIA &&
               entry.reputation==300u+i && entry.difficulty==2u &&
               entry.days==100u+i && entry.career_sequence==2u+i && entry.ship==game.ship_type);
        assert(entry.standing==(i==1u?ST_LEGACY_OUTLAW:i==2u?ST_LEGACY_DEFENDER:ST_LEGACY_NEUTRAL));
        assert(entry.achievements==(i==1u?ST_LEGACY_WILD:i==2u?(ST_LEGACY_MONSTER|ST_LEGACY_DRAGONFLY|ST_LEGACY_SCARAB|ST_LEGACY_GEMULON):i==3u?(ST_LEGACY_REACTOR|ST_LEGACY_JAREK|ST_LEGACY_EXPERIMENT):0u));
        assert(st_save_slot_valid(ram,&a) && st_save_slot_valid(ram+ST_SAVE_SLOT_BYTES,&b));
        latest=(uint8_t)((int32_t)(b-a)>0);
        ram[ST_SAVE_LEGACY_OFFSET(latest)]^=1u;
        assert(st_save_load_progress_slots(&progress,ram) && progress.moon_victories==i);
        assert(st_save_load_slots(&restored,ram) && !restored.game_over);
        st_save_store_profile_slots(ram,&game,&scores);
        st_save_store_profile_slots(ram,&game,&scores); /* Repeat result is idempotent. */
        assert(st_save_load_progress_slots(&progress,ram) && progress.moon_victories==i+1u);
    }
    assert(st_save_load_legacy_entry(&entry,ram,4u) && !strcmp(entry.name,"VICTOR-1") &&
           entry.days==101u && entry.career_sequence==3u && entry.standing==ST_LEGACY_OUTLAW && entry.achievements==ST_LEGACY_WILD);
    assert(st_game_new(&game,333UL,0u));st_save_store_slots(ram,&game);
    assert(st_career_finish(&game,&scores,ST_CAREER_RETIRED));
    st_save_store_profile_slots(ram,&game,&scores);
    assert(st_save_load_legacy_entry(&entry,ram,0u) && !strcmp(entry.name,"VICTOR-5"));
    assert(st_game_new(&game,334UL,0u));st_save_store_slots(ram,&game);
    assert(st_career_copy_name(game.commander_name,"LOST PILOT"));
    game.hull=0u;game.game_over=ST_CAREER_PENDING_DEFEAT;
    st_save_store_slots(ram,&game);
    assert(st_save_load_legacy_entry(&entry,ram,0u) && !strcmp(entry.name,"VICTOR-5"));
    assert(st_career_finish(&game,&scores,ST_CAREER_DEFEAT));
    st_save_store_profile_slots(ram,&game,&scores);
    assert(st_save_load_legacy_entry(&entry,ram,0u) && !strcmp(entry.name,"LOST PILOT") &&
           entry.ending==ST_SCORE_KILLED && entry.days==game.days && entry.career_sequence==9u &&
           entry.standing==ST_LEGACY_NEUTRAL && !entry.achievements);
    assert(st_save_load_progress_slots(&progress,ram) && progress.moon_victories==6u &&
           progress.legacy_count==ST_LEGACY_ENTRIES && !progress.unlock_flags);
    assert(st_save_load_legacy_entry(&entry,ram,1u) && !strcmp(entry.name,"VICTOR-5") &&
           entry.days==105u && entry.career_sequence==7u);
    assert(!st_save_load_legacy_entry(&entry,ram,ST_LEGACY_ENTRIES));
    printf("PASS: legacy archive, moon-only progress, no retired captains, CRC rollback; slots %u bytes\n",
           (unsigned)ST_SAVE_SLOT_BYTES);
}
int main(void){
    int32_t estate,points;
    assert(!st_save_has_slots(ram));
    assert(!st_save_load_scores_slots(&scores,ram));
    assert(st_game_new(&game,123123UL,2u));
    st_save_store_slots(ram,&game);
    game.credits=45000UL;
    game.debt=2000UL;
    game.days=60u;
    st_save_store_slots(ram,&game);
    assert(st_save_load_slots(&restored,ram));
    assert(restored.credits==45000UL && restored.days==60u);
    assert(st_save_load_scores_slots(&scores,ram));
    assert(!scores.entries[0].name[0]);

    estate=st_game_ship_tradein(&game)+43000L;
    assert(st_career_worth(&game)==estate);
    assert(!st_career_finish(&game,&scores,ST_CAREER_DEFEAT));
    game.encounter.active=1u;
    assert(!st_career_finish(&game,&scores,ST_CAREER_RETIRED));
    game.encounter.active=0u;
    assert(st_career_finish(&game,&scores,ST_CAREER_RETIRED));
    points=st_career_points(&game);
    assert(points==st_career_entry_points(&scores.entries[0]));
    assert(scores.entries[0].ending==ST_SCORE_RETIRED);
    assert(!st_career_finish(&game,&scores,ST_CAREER_RETIRED));
    assert(!scores.entries[1].name[0]);
    st_save_store_profile_slots(ram,&game,&scores);
    assert(st_save_load_slots(&restored,ram));
    assert(restored.game_over==ST_CAREER_RETIRED);
    assert(st_save_load_scores_slots(&rankings,ram));
    assert(strcmp(rankings.entries[0].name,"COMMANDER")==0);
    assert(rankings.entries[0].worth==estate);

    /* A torn ranking trailer must roll back the game record along with it. */
    ram[ST_SAVE_SCORE_OFFSET(0u)]^=0x40u;
    assert(st_save_has_slots(ram));
    assert(st_save_load_slots(&restored,ram));
    assert(restored.credits==45000UL && !restored.game_over);
    assert(st_save_load_scores_slots(&rankings,ram));
    assert(!rankings.entries[0].name[0]);
    st_save_store_profile_slots(ram,&game,&scores);

    assert(st_game_new(&game,10101UL,3u));
    st_save_store_slots(ram,&game); /* A new campaign must retain the rankings. */
    assert(st_save_load_slots(&restored,ram));
    assert(!restored.game_over);
    assert(st_save_load_scores_slots(&rankings,ram));
    assert(rankings.entries[0].worth==estate);

    game.hull=0;
    game.debt=100000UL;
    game.game_over=ST_CAREER_PENDING_DEFEAT;
    assert(!st_career_finish(&game,&rankings,ST_CAREER_RETIRED));
    assert(st_career_finish(&game,&rankings,ST_CAREER_DEFEAT));
    assert(!st_career_finish(&game,&rankings,ST_CAREER_DEFEAT));
    assert(rankings.entries[1].ending==ST_SCORE_KILLED);
    assert(rankings.entries[1].worth<0);
    assert(st_career_points(&game)==st_career_entry_points(&rankings.entries[1]));
    assert(!rankings.entries[2].name[0]);
    st_save_store_profile_slots(ram,&game,&rankings);
    assert(st_save_load_slots(&restored,ram));
    assert(restored.game_over==ST_CAREER_DEFEAT);
    assert(st_save_load_scores_slots(&scores,ram));
    assert(scores.entries[0].worth==estate);
    assert(scores.entries[1].worth==rankings.entries[1].worth);

    /* Guard the UI even against an invalid entry with a matching CRC. */
    rankings.entries[0].difficulty=ST_DIFFICULTIES;
    rankings.entries[1].ending=ST_SCORE_MOON+1u;
    st_save_store_profile_slots(ram,&game,&rankings);
    assert(st_save_load_scores_slots(&scores,ram));
    assert(!scores.entries[0].name[0] && !scores.entries[1].name[0]);
    test_personal_bests();
    test_preview_charter();
    test_trade_and_retire();
    test_permanent_progress();
    test_lifetime();
    test_names();
    test_captain_legacy();
    puts("PASS: retire and record defeats once, preserve results, permanent progression, recover interrupted saves");
    return 0;
}
