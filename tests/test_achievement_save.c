/* Private native save format tests; never import these records into the ROM. */
#include "save_codec.h"
#include "career.h"
#include "campaign.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g,loaded;
static STHighScores scores;
static STAchievementState state,prior,decoded;
static uint8_t ram[ST_SAVE_RAM_BANKS][ST_SAVE_RAM_BANK_BYTES],backup[ST_SAVE_RAM_BANK_BYTES];
static void fresh(unsigned n){
    char name[21];
    st_ach_begin(&state);
    assert(st_game_new(&g,97000u+n,2u));
    assert(st_ach_capture_start(&state,&g,20u));
    snprintf(name,sizeof(name),"CAPTAIN %u",n);
    assert(st_career_copy_name(g.commander_name,name));
    st_save_store_achievement_slots(ram[0],&g,&scores,&state);
}
static void verify(void){
    assert(st_save_load_slots(&loaded,ram[0]));
    assert(!memcmp(&loaded,&g,sizeof(g)));
    assert(st_save_load_achievements(&decoded,ram[0]) && st_ach_equal(&state,&decoded));
}
static unsigned latest(void){
    uint32_t a=0,b=0;
    uint8_t x=st_save_slot_valid(ram[0],&a),y=st_save_slot_valid(ram[0]+ST_SAVE_SLOT_BYTES,&b);
    assert(x || y);return y && (!x || (int32_t)(b-a)>0);
}
static void win(void){
    g.days=ST_ACH_MOONSHOT_DAYS+1u;
    g.campaign.moon_bought=1u;g.current=ST_EVENT_UTOPIA;
    assert(st_career_finish(&g,&scores,ST_CAREER_CHARTERED));
    st_ach_observe(&state,&g);
    st_save_store_achievement_slots(ram[0],&g,&scores,&state);
}
int main(void){
    STAchievementStory story,old;
    STProfileProgress progress;
    unsigned i,n;
    size_t start;
    st_scores_clear(&scores);
    assert(!st_save_load_achievements(&decoded,ram[1]));
    fresh(0u);verify();
    state.margin_lo=(uint32_t)(uint64_t)-123456789012LL;state.margin_hi=(uint32_t)((uint64_t)-123456789012LL>>32);
    g.cargo[ST_GOOD_BLASTERS]=1u;g.cost_basis[ST_GOOD_BLASTERS]=100u;state.cargo_proof=1u;
    st_ach_ship(&state,0u);
    st_ach_record(&state,ST_ACH_TYCOON);
    st_save_store_achievement_slots(ram[0],&g,&scores,&state);verify();
    prior=state;
    st_ach_record(&state,ST_ACH_EXPLORER);
    state.margin_lo=0u;state.margin_hi=0x80000000UL;state.cargo_proof=0u;
    st_save_store_achievement_slots(ram[0],&g,&scores,&state);verify();
    n=latest();start=n*ST_SAVE_SLOT_BYTES;
    memcpy(backup,ram[0],sizeof(backup));
    ram[0][ST_SAVE_ACH_OFFSET(n)]^=1u;
    assert(st_save_load_achievements(&decoded,ram[0]) && st_ach_equal(&decoded,&prior));
    memcpy(ram[0],backup,sizeof(backup));
    ram[0][start+3u]=0u; /* payload and CRC present, final magic not committed */
    assert(st_save_load_achievements(&decoded,ram[0]) && st_ach_equal(&decoded,&prior));
    memcpy(ram[0],backup,sizeof(backup));
    state.pending_wormhole=2u;
    st_save_store_achievement_slots(ram[0],&g,&scores,&state);
    assert(!memcmp(ram[0],backup,sizeof(backup)));state.pending_wormhole=0u;
    state.cargo_proof=4u;st_save_store_achievement_slots(ram[0],&g,&scores,&state);
    assert(!memcmp(ram[0],backup,sizeof(backup)));state.cargo_proof=0u;
    state.starting_budget=26u;st_save_store_achievement_slots(ram[0],&g,&scores,&state);
    assert(!memcmp(ram[0],backup,sizeof(backup)));state.starting_budget=20u;
    state.opponent_destroyed=2u;st_save_store_achievement_slots(ram[0],&g,&scores,&state);
    assert(!memcmp(ram[0],backup,sizeof(backup)));state.opponent_destroyed=0u;
    win();verify();assert(st_ach_has(state.profile,ST_ACH_PEACEFUL) && !st_ach_has(state.profile,ST_ACH_PURIST));
    assert(st_save_load_achievement_story(&story,ram[0],0u));
    assert(!strcmp(story.name,"CAPTAIN 0") && st_ach_has(story.facts,ST_ACH_TYCOON));
    assert(st_ach_has(story.new_facts,ST_ACH_TYCOON));old=story;
    st_save_store_achievement_slots(ram[0],&g,&scores,&state);
    assert(st_save_load_progress_slots(&progress,ram[0]) && progress.legacy_count==1u);
    assert(st_save_load_achievement_story(&story,ram[0],0u) && !memcmp(&story,&old,sizeof(story)));
    fresh(1u);assert(st_ach_has(state.profile,ST_ACH_TYCOON) && !st_ach_has(state.career,ST_ACH_TYCOON));
    st_ach_record(&state,ST_ACH_TYCOON);
    win();assert(st_save_load_achievement_story(&story,ram[0],0u));
    assert(!strcmp(story.name,"CAPTAIN 1") && st_ach_has(story.facts,ST_ACH_TYCOON) && !st_ach_has(story.new_facts,ST_ACH_TYCOON));
    assert(!st_ach_has(story.facts,ST_ACH_EXPLORER));
    assert(st_save_load_achievement_story(&story,ram[0],1u) && !memcmp(&story,&old,sizeof(story)));
    fresh(2u);st_ach_record(&state,ST_ACH_PUBLIC_ENEMY);
    assert(st_career_finish(&g,&scores,ST_CAREER_RETIRED));
    st_save_store_achievement_slots(ram[0],&g,&scores,&state);
    assert(st_save_load_progress_slots(&progress,ram[0]) && progress.legacy_count==2u);
    /* First two moons above, one retirement, then two more moons. */
    for(i=3u;i<=4u;i++){fresh(i);win();}
    assert(st_save_load_progress_slots(&progress,ram[0]) && progress.moon_victories==4u);
    assert(!st_ach_has(state.profile,ST_ACH_LEGEND));
    fresh(5u);prior=state;
    assert(!st_ach_has(state.profile,ST_ACH_QUICK_MOON));
    g.days=ST_ACH_MOONSHOT_DAYS;
    g.campaign.moon_bought=1u;g.current=ST_EVENT_UTOPIA;
    st_ach_observe(&state,&g);
    assert(!st_ach_has(state.profile,ST_ACH_LEGEND)); /* purchase alone */
    assert(!st_ach_has(state.profile,ST_ACH_QUICK_MOON));
    assert(st_career_finish(&g,&scores,ST_CAREER_CHARTERED));
    st_ach_observe(&state,&g);
    assert(!st_ach_has(state.profile,ST_ACH_LEGEND)); /* before commit */
    st_save_store_achievement_slots(ram[0],&g,&scores,&state);verify();
    assert(st_save_load_progress_slots(&progress,ram[0]) && progress.moon_victories==5u);
    assert(st_ach_has(state.profile,ST_ACH_LEGEND) && st_ach_has(state.new_this_career,ST_ACH_LEGEND));
    assert(!st_ach_has(state.career,ST_ACH_LEGEND));
    assert(st_save_load_achievement_story(&story,ram[0],0u) && !st_ach_has(story.facts,ST_ACH_LEGEND));
    assert(st_ach_has(state.profile,ST_ACH_QUICK_MOON) && st_ach_has(state.career,ST_ACH_QUICK_MOON));
    assert(st_ach_has(story.facts,ST_ACH_QUICK_MOON) && st_ach_has(story.new_facts,ST_ACH_QUICK_MOON));
    n=latest();memcpy(backup,ram[0],sizeof(backup));
    ram[0][n*ST_SAVE_SLOT_BYTES+3u]=0u;
    assert(st_save_load_progress_slots(&progress,ram[0]) && progress.moon_victories==4u);
    assert(st_save_load_achievements(&decoded,ram[0]) && st_ach_equal(&decoded,&prior));
    memcpy(ram[0],backup,sizeof(backup));
    ram[0][ST_SAVE_ACH_OFFSET(n)]^=1u;
    assert(st_save_load_progress_slots(&progress,ram[0]) && progress.moon_victories==4u);
    assert(st_save_load_achievements(&decoded,ram[0]) && st_ach_equal(&decoded,&prior));
    memcpy(ram[0],backup,sizeof(backup));
    st_save_store_achievement_slots(ram[0],&g,&scores,&state);verify();
    assert(st_save_load_progress_slots(&progress,ram[0]) && progress.moon_victories==5u);
    fresh(6u);assert(st_ach_has(state.profile,ST_ACH_LEGEND) && !st_ach_has(state.new_this_career,ST_ACH_LEGEND));win();
    assert(st_ach_has(state.profile,ST_ACH_QUICK_MOON) && !st_ach_has(state.career,ST_ACH_QUICK_MOON));
    assert(st_save_load_achievement_story(&story,ram[0],0u) && !st_ach_has(story.facts,ST_ACH_QUICK_MOON));
    fresh(7u);win();
    assert(st_save_load_progress_slots(&progress,ram[0]) && progress.legacy_count==5u);
    assert(st_save_load_achievement_story(&story,ram[0],4u) && !strcmp(story.name,"CAPTAIN 3"));
    assert(!st_save_load_achievement_story(&story,ram[0],5u));
    for(i=1u;i<ST_SAVE_RAM_BANKS;i++)assert(!st_save_load_achievements(&decoded,ram[i]));
    /* A committed Hard+ setup discovers a scenario even before winning.
     * An interrupted new-game commit restores the undiscovered profile. */
    {STAchievementState candidate;
     uint8_t offered=st_ach_discovery_offer(&state,progress.moon_victories,123u);
     assert(offered);
     assert(st_ach_prepare_career(&state,&candidate,progress.moon_victories,2u,offered,3u,21u,123u));
     memcpy(backup,ram[0],sizeof(backup));prior=state;
     assert(st_game_new(&g,93001u,3u));
     assert(st_career_copy_name(g.commander_name,"HARD PLUS TEST"));
     st_save_store_achievement_slots(ram[0],&g,&scores,&candidate);
     n=latest();assert(st_save_load_achievements(&decoded,ram[0]) && (decoded.discovered_core&offered));
     ram[0][n*ST_SAVE_SLOT_BYTES+3u]=0u;
     assert(st_save_load_achievements(&decoded,ram[0]) && st_ach_equal(&decoded,&prior));
     memcpy(ram[0],backup,sizeof(backup));
     st_save_store_achievement_slots(ram[0],&g,&scores,&candidate);
     assert(st_save_load_slots(&loaded,ram[0]) && st_save_load_achievements(&decoded,ram[0]));
     assert(decoded.mode==2u && decoded.modifier_mask==offered && decoded.discovered_core==offered);
     assert(!st_ach_has(decoded.profile,ST_ACH_HARD_PLUS));
    }
    /* Actual independent saves in other banks must not disturb player one. */
    memcpy(backup,ram[0],sizeof(backup));
    for(i=1u;i<ST_SAVE_RAM_BANKS;i++){
        memset(&decoded,0,sizeof(decoded));
        st_ach_record(&decoded,ST_ACH_NEWS);
        st_save_store_achievement_slots(ram[i],&g,0,&decoded);
        assert(st_save_load_achievements(&prior,ram[i]) && st_ach_equal(&prior,&decoded));
        assert(!memcmp(backup,ram[0],sizeof(backup)));
    }
    /* Synthetic all-but-one profile: tutorial and completionist publish
     * together, and neither survives rollback to the old copy. */
    memset(ram[0],0,sizeof(ram[0]));memset(&state,0,sizeof(state));
    assert(st_game_new(&g,97020u,2u));
    assert(st_career_copy_name(g.commander_name,"COMPLETE TEST"));
    for(i=0u;i<ST_ACH_COUNT;i++)if(i!=ST_ACH_FLIGHT_SCHOOL && i!=ST_ACH_COMPLETIONIST)
        state.profile[i>>3]|=(uint8_t)(1u<<(i&7u));
    st_save_store_achievement_slots(ram[0],&g,&scores,&state);verify();prior=state;
    st_ach_training_complete(&state);
    st_save_store_achievement_slots(ram[0],&g,&scores,&state);verify();
    assert(st_ach_has(state.profile,ST_ACH_FLIGHT_SCHOOL) && st_ach_has(state.profile,ST_ACH_COMPLETIONIST));
    n=latest();ram[0][n*ST_SAVE_SLOT_BYTES+3u]=0u;
    assert(st_save_load_achievements(&decoded,ram[0]) && st_ach_equal(&decoded,&prior));
    for(i=1u;i<ST_SAVE_RAM_BANKS;i++){
        assert(st_save_load_achievements(&decoded,ram[i]));
        assert(!st_ach_has(decoded.profile,ST_ACH_FLIGHT_SCHOOL) && !st_ach_has(decoded.profile,ST_ACH_COMPLETIONIST));
    }
    assert(ST_SAVE_ACH_BYTES==165u && ST_SAVE_SLOT_BYTES*2u<=ST_SAVE_RAM_BANK_BYTES-2u);
    printf("PASS: %u-byte CRC achievement extension; signed counters, four profiles, torn writes and five named archive snapshots\n",(unsigned)ST_SAVE_ACH_BYTES);
    return 0;
}
