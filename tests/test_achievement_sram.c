/* Selected-profile SRAM integration using the actual mapper adapter and codec.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include <gb/gb.h>
#include "sram_gb.h"
#include "profile_carry.h"
#include "frontier.h"
#include "career.h"
#include "achievement_live.h"
#include "achievement_legacy.h"
#include "audio.h"
#include "campaign.h"
#include "cargo_quests.h"
#include "news.h"
#include "recovery.h"
#include "trade_screen.h"
#include "scenario_rules.h"
#include "map_projection.h"
#include "achievement_explore.h"
#include "opponent.h"
#include "rare_encounters.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t ram[ST_SAVE_CAREERS][ST_SAVE_RAM_BANK_BYTES];
static uint8_t before[ST_SAVE_CAREERS][ST_SAVE_RAM_BANK_BYTES];
static uint8_t selected,enabled;
static unsigned chimes;
static STGame game,loaded;
static STAchievementState state,first,second;
static STHighScores scores;
void st_mock_enable_ram(void){assert(!enabled);enabled=1u;}
void st_mock_disable_ram(void){assert(enabled);enabled=0u;}
void st_mock_switch_ram(uint8_t bank){assert(enabled && bank<ST_SAVE_CAREERS);selected=bank;}
volatile uint8_t *st_mock_ram_window(void){assert(enabled);return ram[selected];}
/* Native test substitutes only mapper and audio hardware; runtime and
 * game/codec functions are the actual review implementation. */
void st_audio_play(uint8_t cue){assert(cue==ST_AUDIO_ACHIEVEMENT);++chimes;}
uint8_t st_sram_load_progress(STProfileProgress *progress){
    uint8_t result;
    ENABLE_RAM;SWITCH_RAM(st_sram_selected_slot());
    result=st_save_load_progress_slots(progress,ST_SRAM_BASE);
    DISABLE_RAM;return result;
}
static void select_player(uint8_t player){
    assert(st_sram_select_slot(player));assert(!enabled);
    st_sram_restore_selected_slot();assert(!enabled && st_sram_selected_slot()==player);
}
static void seal(uint8_t *slot){
    /* Independent reference CRC, to exercise semantic rather than CRC fallback. */
    uint16_t crc=0xffffu;unsigned i,j;
    for(i=4u;i<ST_SAVE_SLOT_BYTES;i++){
        if(i==12u || i==13u)continue;
        crc^=(uint16_t)slot[i]<<8;
        for(j=0u;j<8u;j++)crc=(uint16_t)((crc<<1)^((crc&0x8000u)?0x1021u:0u));
    }
    slot[12]=(uint8_t)crc;slot[13]=(uint8_t)(crc>>8);
}
static void notice_wait(STAchNotice *n,STAchView *v){
    unsigned i;
    for(i=0u;i<ST_ACH_NOTICE_QUIET-1u;i++)assert(st_ach_live_notice_step(n,v,1u)==ST_ACH_NOTICE_NONE);
    assert(st_ach_live_notice_step(n,v,1u)==ST_ACH_NOTICE_SHOW);
}
static void notice_finish(STAchNotice *n,STAchView *v){
    unsigned i;
    for(i=0u;i<ST_ACH_UI_TOAST_FRAMES-1u;i++)assert(st_ach_live_notice_step(n,v,1u)==ST_ACH_NOTICE_NONE);
    assert(st_ach_live_notice_step(n,v,1u)==ST_ACH_NOTICE_ACK);
}
/* Test the actual review wrappers against the uninstrumented engine.
 * Fixture money/contact states isolate action predicates; no synthetic
 * success return or award is injected. */
static uint8_t live_has(const STGame *g,unsigned id){
    STAchView view;
    st_ach_live_view(&view,g);return (uint8_t)((view.earned[id>>3]>>(id&7u))&1u);
}
static void test_live_actions(void){
    uint8_t good,target,rc;unsigned n;
    STGame control;
    STEncounterSession *session;
    STAchView view;
    memset(ram,0,sizeof(ram));select_player(0u);st_scores_clear(&scores);
    assert(st_game_new(&game,93220u,0u));st_ach_live_start(&game);
    st_ach_live_view(&view,&game);assert(view.budget==20u);
    /* Failed pod purchase leaves gameplay and all achievement flags intact. */
    control=game;assert(st_ach_live_pod(&game)==st_recovery_buy_pod(&control));
    assert(!memcmp(&control,&game,sizeof(game)) && !live_has(&game,ST_ACH_POD));
    assert(st_campaign_event(&game)==ST_EVENT_LOTTERY);
    control=game;assert(st_ach_live_quest(&game)==ST_TRADE_OK && st_campaign_accept(&control)==ST_TRADE_OK);
    assert(!memcmp(&control,&game,sizeof(game)) && live_has(&game,ST_ACH_LOTTERY));
    control=game;assert(st_ach_live_news(&game)==ST_TRADE_OK && st_news_buy(&control)==ST_TRADE_OK);
    assert(!memcmp(&control,&game,sizeof(game)) && live_has(&game,ST_ACH_NEWS));
    control=game;assert(st_ach_live_news(&game)==ST_TRADE_OK && !memcmp(&control,&game,sizeof(game)));
    assert(st_game_borrow(&game,500u));control=game;
    assert(st_ach_live_repay(&game,UINT32_MAX)==st_game_repay(&control,UINT32_MAX));
    assert(!memcmp(&control,&game,sizeof(game)) && !game.debt && live_has(&game,ST_ACH_DEBT_FREE));
    game.credits=500000u;game.galaxy.systems[game.current].market.tech=7u;
    control=game;assert(st_ach_live_pod(&game)==ST_TRADE_OK && st_recovery_buy_pod(&control)==ST_TRADE_OK);
    assert(!memcmp(&control,&game,sizeof(game)) && live_has(&game,ST_ACH_POD));
    control=game;
    assert(st_ach_live_ship(&game,ST_SHIP_GRASSHOPPER,0u)==ST_TRADE_OK && st_game_purchase_ship_selected(&control,ST_SHIP_GRASSHOPPER,0u)==ST_TRADE_OK);
    assert(!memcmp(&control,&game,sizeof(game)) && live_has(&game,ST_ACH_SHIPWRIGHT));
    control=game;assert(st_ach_live_equip(&game,ST_EQUIP_WEAPON,0u)==ST_TRADE_OK && st_game_buy_equipment(&control,ST_EQUIP_WEAPON,0u)==ST_TRADE_OK);
    assert(!memcmp(&control,&game,sizeof(game)) && live_has(&game,ST_ACH_UPGRADE));
    /* Real warp and real encounter resolution, including arrival deferral. */
    for(n=0u;n<32u;n++){
        assert(st_game_new(&game,93220u+n,0u));
        game.preferences|=ST_PREF_IGNORE_POLICE|ST_PREF_IGNORE_PIRATES|ST_PREF_IGNORE_TRADERS|ST_PREF_IGNORE_ORBIT;
        for(target=0u;target<ST_SYSTEMS;target++){
            if(target==game.current || st_is_wormhole_route(&game.galaxy,game.current,target) || !st_within_travel_range(&game.galaxy.systems[game.current],&game.galaxy.systems[target],game.fuel))continue;
            control=game;rc=st_game_travel(&control,target);
            if(rc==ST_TRADE_OK && !control.encounter.active && !control.game_over)break;
        }
        if(target<ST_SYSTEMS)break;
    }
    assert(n<32u && target<ST_SYSTEMS);st_ach_live_start(&game);
    assert(st_ach_live_travel(&game,target,0u,0u)==ST_TRADE_OK && !memcmp(&control,&game,sizeof(game)));
    assert(live_has(&game,ST_ACH_FIRST_FLIGHT));
    /* Rejected warp and cargo actions cannot award or perturb gameplay. */
    control=game;assert(st_ach_live_travel(&game,game.current,0u,0u)==ST_TRAVEL_INVALID && !memcmp(&control,&game,sizeof(game)));
    good=ST_GOODS;assert(st_ach_live_dump(&game,good,1u)!=ST_TRADE_OK && !memcmp(&control,&game,sizeof(game)));
    assert(st_ach_live_save(&game,&scores));
    assert(st_ach_live_load(&loaded)==ST_RESTORE_OK && !memcmp(&game,&loaded,sizeof(game)));
    /* A real flee command escapes at low hull then repairs on arrival.
     * Prepare/cancel rolls back the game and never publishes a flag. */
    assert(st_game_new(&game,93220u,0u));st_ach_live_start(&game);
    game.credits=50000u;game.preferences|=ST_PREF_AUTO_REPAIR;game.hull=10u;
    game.encounter.active=1u;game.encounter.arrival_pending=1u;game.encounter.kind=ST_ENC_PIRATE;
    session=&game.encounter.session;session->difficulty=0u;session->phase=ST_ENC_ACTIVE;session->hostile=1u;
    session->opponent.kind=ST_ENC_PIRATE;session->opponent.ship.ship_type=ST_SHIP_GNAT;
    session->opponent.ship.hull=100u;session->player.hull=game.hull;session->player.max_hull=st_game_hull_max(&game);
    memset(session->opponent.ship.weapon,-1,sizeof(session->opponent.ship.weapon));
    loaded=game;control=game;
    assert(st_game_encounter_action(&control,ST_ENC_ACTION_FLEE)==ST_ENC_OUTCOME_ESCAPED);
    assert(st_ach_live_prepare_encounter(&game,ST_ENC_ACTION_FLEE)==ST_ENC_OUTCOME_ESCAPED);
    assert(!memcmp(&control,&game,sizeof(game)) && !live_has(&game,ST_ACH_CLOSE_CALL));
    assert(!st_ach_live_save(&game,&scores));
    game=loaded;st_ach_live_cancel_encounter();st_ach_live_commit_encounter(&game);
    assert(!live_has(&game,ST_ACH_CLOSE_CALL));
    assert(st_ach_live_prepare_encounter(&game,ST_ENC_ACTION_FLEE)==ST_ENC_OUTCOME_ESCAPED);
    st_ach_live_commit_encounter(&game);assert(live_has(&game,ST_ACH_CLOSE_CALL));
    st_ach_live_commit_encounter(&game);assert(!memcmp(&control,&game,sizeof(game)));
    /* Final result observes the committed ending, not merely a moon purchase. */
    game.campaign.moon_bought=1u;game.current=ST_EVENT_UTOPIA;game.days=199u;
    assert(st_ach_live_save(&game,&scores) && !live_has(&game,ST_ACH_FIRST_MOON));
    assert(st_career_finish(&game,&scores,ST_CAREER_CHARTERED));
    assert(st_ach_live_save(&game,&scores));
    assert(st_ach_live_load(&loaded)==ST_RESTORE_OK);
    assert(live_has(&loaded,ST_ACH_FIRST_MOON) && live_has(&loaded,ST_ACH_MOON_BEGINNER) && live_has(&loaded,ST_ACH_QUICK_MOON));
    assert(live_has(&loaded,ST_ACH_PEACEFUL) && live_has(&loaded,ST_ACH_LOW_COST_MOON));
    /* The saved flags reflect the same committed record. */
    assert(st_sram_read_achievements(&state));
    for(n=0u;n<ST_ACH_COUNT;n++)assert(st_ach_has(state.profile,n)==live_has(&loaded,n));
    puts("PASS: actual command wrapper parity, known start, canceled vs revealed combat, and committed moon victory");
}
/* A real prior-result transaction, followed by actual accepted travel and
 * a separately accepted/claimed survey. The archived accomplishment is
 * a fixture; the new career never receives injected achievement flags. */
static uint8_t travel_legacy(uint8_t dest,uint8_t live_run){
    unsigned i,j;
    if((live_run?st_ach_live_travel(&game,dest,0u,0u):st_game_travel(&game,dest))!=ST_TRADE_OK)return 0u;
    for(i=0u;i<200u && game.encounter.active && !game.game_over;i++){
        uint8_t actions[4],sel=0u,n=st_game_encounter_options(&game,actions,&sel),act=255u;
        for(j=0u;j<n;j++)if(actions[j]==ST_ENC_ACTION_IGNORE || actions[j]==ST_ENC_ACTION_INSPECT){act=actions[j];break;}
        if(act==255u)for(j=0u;j<n;j++)if(actions[j]==ST_ENC_ACTION_FLEE){act=actions[j];break;}
        if(act==255u)return 0u;
        if((live_run?st_ach_live_encounter(&game,act):st_game_encounter_action(&game,act))==ST_ENC_OUTCOME_INVALID)return 0u;
    }
    return !game.game_over && !game.encounter.active && !game.encounter.arrival_pending && game.current==dest;
}
/* Seed 105 has a peaceful trader on the first wormhole link. Exercise
 * both automatic arrival and finishing the trip after a mid-flight load. */
static void test_meltdown_awards(void){
    uint8_t skip,pod,meltdown,target;
    for(skip=0u;skip<2u;skip++)for(pod=0u;pod<2u;pod++)for(meltdown=0u;meltdown<2u;meltdown++){
        memset(ram,0,sizeof(ram));select_player(0u);st_scores_clear(&scores);
        assert(st_game_new(&game,105u,0u));st_ach_live_start(&game);
        game.current=game.galaxy.wormholes[0];target=game.galaxy.wormholes[1];
        game.services.escape_pod=pod;
        if(meltdown){
            game.cargo_quests.reactor=ST_REACTOR_MELTDOWN-1u;
            game.cargo_quests.locations[ST_REACTOR_OFFER]=ST_EVENT_NO_LOCATION;
        }
        if(skip)game.preferences|=ST_PREF_IGNORE_TRADERS|ST_PREF_IGNORE_ORBIT;
        assert(st_ach_live_travel(&game,target,0u,0u)==ST_TRADE_OK);
        assert(game.encounter.active==!skip);
        if(!skip){
            assert(game.encounter.kind==ST_ENC_TRADER);
            assert(st_ach_live_save(&game,&scores) && st_ach_live_load(&game)==ST_RESTORE_OK);
            assert(!live_has(&game,ST_ACH_WORMHOLE) && !live_has(&game,ST_ACH_SECOND_CHANCE));
            assert(st_ach_live_encounter(&game,ST_ENC_ACTION_IGNORE)==ST_ENC_OUTCOME_ADVANCED);
        }
        assert(!game.encounter.active && game.current==target);
        assert((game.cargo_quests.notice==ST_CARGO_NOTICE_MELTDOWN)==meltdown);
        assert(game.game_over==(meltdown && !pod?ST_CAREER_PENDING_DEFEAT:0u));
        assert(game.services.escape_pod==(pod && !meltdown));
        assert(st_ach_live_save(&game,&scores) && st_ach_live_load(&loaded)==ST_RESTORE_OK);
        assert(st_sram_read_achievements(&state) && !state.pending_wormhole);
        assert(live_has(&loaded,ST_ACH_SECOND_CHANCE)==(pod && meltdown));
        assert(live_has(&loaded,ST_ACH_WORMHOLE)==!meltdown);
    }
    puts("PASS: pod rescue, fatal meltdown and ordinary wormhole awards across contact and reload");
}
static void check_survey_map(uint8_t expected){
    uint8_t worlds[ST_MAP_QUEST_MAX],n=st_map_quest_targets(&game,worlds);
    assert(n==(expected<ST_SYSTEMS?1u:0u));
    if(n){
        assert(worlds[0]==expected);
        if(st_map_is_reachable(&game,expected)){
            assert(st_map_next_quest(&game,game.current,1u)==expected);
            assert(st_map_next_quest(&game,game.current,0u)==expected);
        }
    }
}
static void test_live_legacy(void){
    unsigned seed;
    STLegacyAssignment q;
    STAchievementStory story;
    uint8_t fact,origin,target;uint32_t cash;
    char title[21];
    memset(ram,0,sizeof(ram));select_player(0u);st_scores_clear(&scores);
    memset(&state,0,sizeof(state));
    assert(st_game_new(&game,97001u,0u));assert(st_career_copy_name(game.commander_name,"MIRA VOSS"));
    st_ach_record(&state,ST_ACH_CARTOGRAPHER);
    assert(st_sram_save_achievement_profile(0u,&game,&scores,&state));
    assert(!st_save_find_achievement_story(&story,ram[0],"ORION VALE",&fact));
    game.campaign.moon_bought=1u;game.current=ST_EVENT_UTOPIA;
    assert(st_career_finish(&game,&scores,ST_CAREER_CHARTERED));st_ach_observe(&state,&game);
    assert(st_sram_save_achievement_profile(0u,&game,&scores,&state));
    assert(st_save_find_achievement_story(&story,ram[0],"ORION VALE",&fact) && !strcmp(story.name,"MIRA VOSS"));
    assert(!st_save_find_achievement_story(&story,ram[0],"MIRA VOSS",&fact));
    {
        const uint8_t classic[4]={5,5,5,5},extra[4]={6,5,5,5};
        unsigned distance;
        assert(st_ach_live_create(&game,100000u,2u,extra,"ORION VALE"));
        assert(st_ach_live_news(&game)==ST_TRADE_OK && st_ach_live_legacy_open(&game,1u));
        assert(st_ach_live_legacy_view(&game,&q)==ST_LEGACY_OFFER && st_ach_live_legacy_paid());
        distance=st_travel_distance(&game.galaxy.systems[q.origin],&game.galaxy.systems[q.target]);
        assert(distance==8u && distance<=game.fuel && 2u*distance>game.fuel);
        assert(st_ach_live_legacy_action(&game) && travel_legacy(q.target,1u));
        assert(game.fuel<distance && st_game_refuel(&game,(uint8_t)distance)==ST_TRADE_OK);
        assert(travel_legacy(q.origin,1u));
        assert(st_ach_live_create(&game,100006u,2u,classic,"ORION VALE"));
        assert(st_ach_live_news(&game)==ST_TRADE_OK && st_ach_live_legacy_open(&game,1u));
        assert(st_ach_live_legacy_view(&game,&q)==ST_LEGACY_OFFER && !st_ach_live_legacy_paid());
        assert(st_ach_live_legacy_action(&game));
        assert(travel_legacy(q.target,1u) && travel_legacy(q.origin,1u));
        cash=game.credits;
        assert(st_ach_live_legacy_action(&game) && game.credits==cash);
        assert(live_has(&game,ST_ACH_LEGACY_QUEST) && !st_ach_live_legacy_action(&game));
    }
    /* Find a naturally generated route that the ordinary engine survives.
     * The real command wrapper then executes the same route. */
    for(seed=97002u;seed<97102u;seed++){
        assert(st_game_new(&game,seed,0u));assert(st_career_copy_name(game.commander_name,"ORION VALE"));
        st_ach_begin(&state);assert(!st_sram_offer_legacy(1u,&state,&game));
        if(!st_sram_offer_legacy(0u,&state,&game))continue;
        origin=state.assignment.origin;target=state.assignment.target;loaded=game;
        if(travel_legacy(target,0u) && travel_legacy(origin,0u)){game=loaded;break;}
    }
    {
        const uint8_t extra[4]={6,5,5,5};
        assert(seed<97102u && st_ach_live_create(&game,seed,0u,extra,"ORION VALE"));
        assert(st_ach_live_legacy_paid());
    }
    assert(!st_ach_live_legacy_available(&game,1u) && !st_ach_live_legacy_available(&game,0u));
    assert(!st_ach_live_legacy_open(&game,1u) && !st_ach_live_legacy_action(&game));
    assert(st_ach_live_save(&game,&scores));
    assert(st_ach_live_news(&game)==ST_TRADE_OK);
    assert(st_ach_live_legacy_available(&game,1u) && !st_ach_live_legacy_available(&game,0u));
    assert(st_ach_live_legacy_open(&game,1u) && !st_ach_live_legacy_open(&game,1u));
    assert(st_ach_live_legacy_view(&game,&q)==ST_LEGACY_OFFER && !strcmp(q.name,"MIRA VOSS"));
    assert(q.origin==origin && q.target==target);
    check_survey_map(ST_SYSTEMS);
    st_ach_ui_fact_title(q.fact,title);assert(*title && !strcmp(title,st_ach_title(state.profile,q.fact)));
    assert(live_has(&game,ST_ACH_LEGACY_NEWS) && !live_has(&game,ST_ACH_LEGACY_QUEST));
    assert(st_ach_live_legacy_action(&game) && !st_ach_live_legacy_action(&game));
    assert(st_ach_live_save(&game,&scores));assert(st_ach_live_load(&game)==ST_RESTORE_OK);
    assert(st_ach_live_legacy_view(&game,&q)==ST_LEGACY_ACCEPTED);
    check_survey_map(target);
    st_map_pin(&game,target,1u);
    assert(st_map_pinned_world(&game)==target);
    assert(st_ach_live_save(&game,&scores));
    {
        uint8_t worlds[ST_MAP_QUEST_MAX];
        game.campaign.moon_bought=1u;
        assert(st_map_quest_targets(&game,worlds)==(target==ST_EVENT_UTOPIA?1u:2u));
        assert(worlds[0]==ST_EVENT_UTOPIA);
        game.campaign.moon_bought=0u;
    }
    select_player(1u);check_survey_map(ST_SYSTEMS);assert(!st_ach_live_legacy_available(&game,0u) && !st_ach_live_legacy_action(&game));
    select_player(0u);assert(st_ach_live_load(&game)==ST_RESTORE_OK);
    assert(travel_legacy(target,1u));assert(st_ach_live_legacy_view(&game,&q)==ST_LEGACY_REPORT);
    assert(!st_ach_live_legacy_action(&game));
    assert(st_ach_live_save(&game,&scores));assert(st_ach_live_load(&game)==ST_RESTORE_OK);
    check_survey_map(origin);assert(st_map_pinned_world(&game)==origin);
    assert(travel_legacy(origin,1u));
    check_survey_map(origin);assert(st_map_pinned_world(&game)==origin);
    /* A report can cross the wealth threshold only until the next purchase. */
    game.credits+=1000000L-ST_LEGACY_REWARD-st_career_worth(&game);
    cash=game.credits;
    assert(st_ach_live_save(&game,&scores) && !live_has(&game,ST_ACH_MILLIONAIRE));
    assert(st_ach_live_legacy_view(&game,&q)==ST_LEGACY_REPORT && !live_has(&game,ST_ACH_LEGACY_QUEST));
    assert(st_ach_live_legacy_action(&game) && game.credits==cash+ST_LEGACY_REWARD);
    assert(!st_ach_live_legacy_action(&game) && game.credits==cash+ST_LEGACY_REWARD);
    assert(st_career_worth(&game)==1000000L && live_has(&game,ST_ACH_MILLIONAIRE));
    assert(st_ach_live_news(&game)==ST_TRADE_OK && st_career_worth(&game)<1000000L);
    cash=game.credits;
    assert(st_ach_live_save(&game,&scores));assert(st_ach_live_load(&game)==ST_RESTORE_OK);
    assert(live_has(&game,ST_ACH_MILLIONAIRE));
    assert(st_ach_live_legacy_view(&game,&q)==ST_LEGACY_DONE && live_has(&game,ST_ACH_LEGACY_QUEST));
    assert(!st_ach_live_legacy_action(&game) && game.credits==cash);
    check_survey_map(ST_SYSTEMS);assert(st_map_pinned_world(&game)==ST_SYSTEMS);
    puts("PASS: real live legacy story, paid read, accept, actual round-trip, explicit single claim, slot guard and reload");
}
/* Compare the same funded round trip without opening the dispatch, after
 * backing out, and after accepting. Comparing the entire game includes RNG,
 * prices, inventory, deadlines, score inputs and the lifetime ledger. */
static void test_courier(void){
    const uint8_t extra[4]={6,5,5,5};
    STLegacyAssignment q;
    STGame start,control;
    uint32_t seed,a,b,cash=0u;
    uint8_t matches=0u,fuel;
    memset(ram,0,sizeof(ram));select_player(0u);st_scores_clear(&scores);
    memset(&state,0,sizeof(state));
    assert(st_game_new(&game,97001u,0u) && st_career_copy_name(game.commander_name,"MIRA VOSS"));
    st_ach_record(&state,ST_ACH_MERCHANT);
    assert(st_sram_save_achievement_profile(0u,&game,&scores,&state));
    game.campaign.moon_bought=1u;game.current=ST_EVENT_UTOPIA;
    assert(st_career_finish(&game,&scores,ST_CAREER_CHARTERED));
    st_ach_observe(&state,&game);
    assert(st_sram_save_achievement_profile(0u,&game,&scores,&state));
    for(seed=97002u;seed<97202u && matches<20u;seed++){
        assert(st_ach_live_create(&game,seed,0u,extra,"ORION VALE"));
        assert(st_game_new_commander_budget(&control,seed,0u,6u,5u,5u,5u,21u));
        assert(st_career_copy_name(control.commander_name,"ORION VALE"));
        assert(!memcmp(&control,&game,sizeof(game)));
        assert(st_ach_live_news(&game)==ST_TRADE_OK);
        if(!st_ach_live_legacy_available(&game,1u))continue;
        start=game;
        assert(st_ach_live_legacy_open(&game,1u));
        assert(st_ach_live_legacy_view(&game,&q)==ST_LEGACY_OFFER && q.fact==ST_ACH_MERCHANT);
        assert(!memcmp(&start,&game,sizeof(game)));
        if(st_travel_distance(&game.galaxy.systems[q.origin],&game.galaxy.systems[q.target])>game.fuel/2u)continue;
        if(!travel_legacy(q.target,0u) || !travel_legacy(q.origin,0u))continue;
        control=game;game=start;
        assert(travel_legacy(q.target,1u) && travel_legacy(q.origin,1u));
        assert(st_ach_live_legacy_view(&game,&q)==ST_LEGACY_OFFER && !q.jumps);
        assert(!memcmp(&control,&game,sizeof(game)));
        game=start;
        /* Reopen the same starting state before taking the contract. */
        assert(st_ach_live_create(&game,seed,0u,extra,"ORION VALE"));
        assert(st_ach_live_news(&game)==ST_TRADE_OK && st_ach_live_legacy_open(&game,1u));
        game.campaign_extra.invasion=1u;
        assert(st_ach_live_legacy_blocked(&game) && !st_ach_live_legacy_action(&game));
        game.campaign_extra.invasion=0u;
        fuel=game.fuel;game.fuel=0u;assert(!st_ach_live_legacy_action(&game));game.fuel=fuel;
        assert(st_ach_live_legacy_action(&game));
        assert(st_ach_live_travel(&game,q.origin,0u,0u)!=ST_TRADE_OK);
        assert(st_ach_live_legacy_view(&game,&q)==ST_LEGACY_ACCEPTED && !q.jumps);
        assert(travel_legacy(q.target,1u));
        assert(st_ach_live_legacy_view(&game,&q)==ST_LEGACY_ACCEPTED && q.jumps==1u);
        assert(st_ach_live_legacy_action(&game) && !st_ach_live_legacy_action(&game));
        assert(travel_legacy(q.origin,1u));
        assert(st_ach_live_legacy_view(&game,&q)==ST_LEGACY_REPORT && q.jumps==2u);
        assert(!memcmp(&game,&control,sizeof(game)));
        cash=game.credits;
        assert(st_ach_live_save(&game,&scores));
        assert(st_ach_live_legacy_action(&game) && !st_ach_live_legacy_action(&game));
        control.credits+=ST_LEGACY_REWARD;
        assert(!memcmp(&control,&game,sizeof(game)));
        ++matches;
    }
    assert(matches==20u);
    /* Tear the final publication. Both money and unclaimed receipt roll
     * back together. Retrying produces exactly the uninterrupted result. */
    assert(st_ach_live_save(&game,&scores));
    assert(st_save_slot_valid(ram[0],&a) && st_save_slot_valid(ram[0]+ST_SAVE_SLOT_BYTES,&b));
    ram[0][(b>a?ST_SAVE_SLOT_BYTES:0u)+3u]=0u;
    assert(st_ach_live_load(&game)==ST_RESTORE_OK && game.credits==cash);
    assert(st_ach_live_legacy_view(&game,&q)==ST_LEGACY_REPORT && q.jumps==2u);
    memcpy(before,ram,sizeof(ram));
    assert(st_ach_live_legacy_action(&game) && st_ach_live_save(&game,&scores));
    assert(st_ach_live_load(&game)==ST_RESTORE_OK && !st_ach_live_legacy_action(&game));
    assert(game.credits==cash+ST_LEGACY_REWARD && st_lifetime_read(&game,ST_MARGIN)==0u);
    assert(st_ach_live_budget(&fuel)==21u);
    /* Fly away instead of filing. A third jump ending elsewhere expires
     * the job, including after reset. No badge, cash or trackable target. */
    memcpy(ram,before,sizeof(ram));assert(st_ach_live_load(&game)==ST_RESTORE_OK);
    assert(st_game_refuel(&game,st_game_fuel_tanks(&game))==ST_TRADE_OK);
    assert(travel_legacy(q.target,1u));
    assert(st_ach_live_save(&game,&scores) && st_ach_live_load(&game)==ST_RESTORE_OK);
    assert(st_ach_live_legacy_view(&game,&q)==ST_LEGACY_EXPIRED && q.jumps==3u);
    assert(!st_ach_live_legacy_action(&game) && !live_has(&game,ST_ACH_LEGACY_QUEST));
    check_survey_map(ST_SYSTEMS);
    assert(st_sram_read_achievements(&state));
    state.assignment.jumps=4u;assert(!st_ach_state_valid(&state));
    /* A contact on the final return delays filing but costs no extra jump. */
    memcpy(ram,before,sizeof(ram));assert(st_ach_live_load(&game)==ST_RESTORE_OK);
    assert(st_sram_read_achievements(&state));
    game.encounter.arrival_pending=1u;st_legacy_progress(&state,&game,1u);
    assert(state.assignment.jumps==3u && !st_legacy_advance(&state,&game));
    game.encounter.arrival_pending=0u;st_legacy_progress(&state,&game,0u);
    assert(st_legacy_advance(&state,&game) && game.credits==cash+ST_LEGACY_REWARD);
    puts("PASS: 20 matched NG+ routes, only 600 cr on filing, torn claim, expiry and last-jump contact");
}
/* The victory location/purchase are fixtures. The actual completion API,
 * save writer, selected-player limits and career constructor do the rest. */
static void test_live_ng(void){
    static const uint8_t classic[4]={5,5,5,5},extra[4]={6,5,5,5},maximum[4]={10,5,5,5},bad[4]={10,6,5,5};
    STGame old,control;STNGScores ranks,old_ranks;
    STProfileProgress progress;STAchView v;STHighScores classic_scores;
    uint8_t difficulty;unsigned wins;
    memset(ram,0,sizeof(ram));select_player(0u);st_scores_clear(&scores);
    assert(st_ach_live_budget(&difficulty)==20u && difficulty==3u);
    assert(st_game_new(&game,98200u,2u));old=game;memcpy(before,ram,sizeof(ram));
    assert(!st_ach_live_create(&game,98201u,4u,classic,"FIRST"));
    assert(!st_ach_live_create(&game,98201u,3u,extra,"FIRST"));
    assert(!memcmp(&old,&game,sizeof(game)) && !memcmp(before,ram,sizeof(ram)));
    assert(st_ach_live_create(&game,98201u,3u,classic,"FIRST"));
    assert(st_game_new_commander(&control,98201u,3u,5,5,5,5));
    assert(st_career_copy_name(control.commander_name,"FIRST"));assert(!memcmp(&game,&control,sizeof(game)));
    assert(st_ach_live_save(&game,&scores));
    game.campaign.moon_bought=1u;game.current=ST_EVENT_UTOPIA;game.days=190u;
    assert(st_ach_live_save(&game,&scores));assert(st_ach_live_budget(&difficulty)==20u);
    assert(st_ach_live_finish(&game,&scores,ST_CAREER_CHARTERED));
    assert(st_ach_live_budget(&difficulty)==20u); /* ending not yet committed */
    assert(st_ach_live_save(&game,&scores));assert(st_ach_live_budget(&difficulty)==21u && difficulty==4u);
    classic_scores=scores;
    assert(st_sram_load_ng_scores(&ranks) && !ranks.entries[0].score.name[0]);
    assert(st_ach_live_save(&game,&scores) && st_ach_live_budget(&difficulty)==21u);
    old=game;assert(!st_ach_live_create(&game,98202u,4u,maximum,"TOO MANY"));assert(!memcmp(&old,&game,sizeof(game)));
    /* Exactly 20 points still allowed after the cap rises. */
    assert(st_ach_live_create(&game,98202u,4u,classic,"PURIST"));
    st_ach_live_view(&v,&game);assert(v.budget==20u && v.difficulty==4u);
    assert(st_ach_live_save(&game,&scores));game.campaign.moon_bought=1u;game.current=ST_EVENT_UTOPIA;game.days=200u;
    assert(st_ach_live_finish(&game,&scores,ST_CAREER_CHARTERED));assert(st_ach_live_save(&game,&scores));
    assert(live_has(&game,ST_ACH_PURIST));classic_scores=scores;
    assert(st_save_result_best(ram[0])==ST_BEST_FIRST);
    /* More points are optional and do not contaminate the classic board. */
    for(wins=2u;wins<=5u;wins++){
        assert(st_ach_live_budget(&difficulty)==20u+wins);
        assert(st_ach_live_create(&game,98210u+wins,4u,extra,"NG CAPTAIN"));
        assert(game.commander_pilot==6u && game.credits==1000u);
        assert(st_ach_live_save(&game,&scores));
        assert(st_ach_live_load(&loaded)==ST_RESTORE_OK && !memcmp(&game,&loaded,sizeof(game)));
        st_ach_live_view(&v,&loaded);assert(v.budget==21u);
        game.campaign.moon_bought=1u;game.current=ST_EVENT_UTOPIA;game.days=(uint16_t)(250u-wins);
        assert(st_ach_live_finish(&game,&scores,ST_CAREER_CHARTERED));assert(!memcmp(&scores,&classic_scores,sizeof(scores)));
        assert(st_ach_live_save(&game,&scores));assert(st_sram_load_ng_scores(&ranks));
        /* First assisted Impossible win is slower than the Classic win. */
        assert(st_save_result_best(ram[0])==(wins==2u?ST_BEST_FIRST:ST_BEST_NEW));
        assert(st_save_result_best(ram[1])==ST_BEST_NONE);
        assert(!strcmp(ranks.entries[0].score.name,"NG CAPTAIN") && ranks.entries[0].budget==21u && !ranks.entries[0].mode);
        old_ranks=ranks;assert(st_ach_live_save(&game,&scores));assert(st_sram_load_ng_scores(&ranks) && !memcmp(&old_ranks,&ranks,sizeof(ranks)));
        assert((wins>=3u)==!!ranks.entries[1].score.name[0]);
        assert((wins>=4u)==!!ranks.entries[2].score.name[0]);
        /* All values strictly improve with these matched day counts. */
        if(wins>=4u)assert(ranks.entries[0].score.days<ranks.entries[1].score.days && ranks.entries[1].score.days<ranks.entries[2].score.days);
    }
    assert(st_sram_load_progress(&progress) && progress.moon_victories==6u);
    assert(st_ach_live_budget(&difficulty)==25u && difficulty==4u);
    old=game;assert(!st_ach_live_create(&game,98230u,4u,bad,"TOO MANY"));assert(!memcmp(&old,&game,sizeof(game)));
    assert(st_ach_live_create(&game,98230u,4u,maximum,"FIVE BONUS"));
    assert(st_ach_live_save(&game,&scores));st_ach_live_view(&v,&game);assert(v.budget==25u);
    assert(st_sram_load_ng_scores(&ranks) && !memcmp(&old_ranks,&ranks,sizeof(ranks)));
    select_player(1u);assert(st_ach_live_budget(&difficulty)==20u && difficulty==3u);
    assert(!st_sram_load_ng_scores(&ranks));assert(!ranks.entries[0].score.name[0]);
    assert(!st_ach_live_finish(&game,&scores,ST_CAREER_RETIRED));
    old=game;assert(!st_ach_live_create(&game,98230u,4u,maximum,"WRONG PLAYER"));assert(!memcmp(&old,&game,sizeof(game)));
    select_player(0u);assert(st_ach_live_load(&loaded)==ST_RESTORE_OK);st_ach_live_view(&v,&loaded);assert(v.budget==25u);
    assert(st_sram_load_ng_scores(&ranks) && !memcmp(&old_ranks,&ranks,sizeof(ranks)));
    puts("PASS: committed moon unlocks, optional 20..25 skill budget, Purist, separate top-three NG+ ranks, idempotence and player isolation");
}
/* The historical moon endings below use the actual ending API and CRC
 * writer with a labeled ending fixture. Challenge rules use real engine
 * queries/commands and never a process-global configuration. */
static void scenario_win(void){
    game.campaign.moon_bought=1u;game.current=ST_EVENT_UTOPIA;game.days=200u;
    assert(st_ach_live_finish(&game,&scores,ST_CAREER_CHARTERED));
    assert(st_ach_live_save(&game,&scores));
}
static void test_smuggler(void){
    static const uint8_t classic[4]={5,5,5,5},bonus[4]={6,5,5,5};
    STGame shop,trial;
    uint8_t i,index,world=0u,seen[100]={0};
    unsigned seed,count=0u;
    uint16_t fine;
    uint32_t a,b,refund;
    memset(ram,0,sizeof(ram));select_player(0u);st_scores_clear(&scores);
    assert(st_ach_live_create(&game,98010u,2u,classic,"PIONEER"));
    game.campaign.moon_bought=1u;
    assert(st_ach_live_save(&game,&scores));
    assert(!st_ach_live_create(&game,98011u,2u,bonus,"TOO EARLY"));
    scenario_win();
    assert(st_ach_live_create(&game,98012u,2u,classic,"CLASSIC"));
    game.credits=50000u;
    game.galaxy.systems[game.current].market.politics=0u;
    game.galaxy.systems[game.current].market.tech=5u;
    assert(ST_GADGET_OFFERS(&game)==5u);
    assert(st_game_buy_equipment(&game,ST_EQUIP_GADGET,ST_GADGET_SMUGGLER)==ST_TRADE_UNAVAILABLE);
    assert(st_ach_live_create_mode(&game,98013u,3u,classic,"BORDER",2u,0u));
    assert(ST_GADGET_OFFERS(&game)==6u);
    assert(st_ach_live_create(&game,98014u,2u,bonus,"CARGO"));
    assert(ST_GADGET_OFFERS(&game)==6u && game.gadget[0]<0);
    for(i=0u;i<ST_SYSTEMS;i++){
        STWorldMarket w=game.galaxy.systems[i].market;
        if(!w.politics && w.tech==5u){world=i;break;}
    }
    assert(i<ST_SYSTEMS);
    game.current=world;st_game_mark_visited(&game,world);st_game_quotes(&game);
    game.credits=50000u;
    assert(st_ach_live_save(&game,&scores));
    assert(st_save_slot_valid(ram[0],&a) && st_save_slot_valid(ram[0]+ST_SAVE_SLOT_BYTES,&b));
    index=b>a;
    /* Both obsolete records have correct CRCs and the same byte length. */
    memcpy(before,ram,sizeof(ram));
    for(i=0u;i<2u;i++){
        uint8_t *slot=ram[0]+i*ST_SAVE_SLOT_BYTES;
        slot[4]=0x19u;slot[5]=0xaau;seal(slot);
        assert(!st_save_slot_valid(slot,0));
    }
    assert(!st_save_has_slots(ram[0]) && st_ach_live_load(&loaded)==ST_RESTORE_FAILED);
    memcpy(ram,before,sizeof(ram));
    /* A missing eligibility flag in the current format is invalid, too. */
    ram[0][ST_SAVE_FIELD_OFFSET(index,career_extension)+ST_NG_CAREER_BYTE]=0u;
    seal(ram[0]+index*ST_SAVE_SLOT_BYTES);
    assert(st_ach_live_load(&loaded)==ST_RESTORE_RECOVERED && !loaded.career_extension[ST_NG_CAREER_BYTE]);
    memcpy(ram,before,sizeof(ram));
    assert(st_ach_live_load(&loaded)==ST_RESTORE_OK && !memcmp(&game,&loaded,sizeof(game)));
    assert(ST_SHOP_ITEM(ST_EQUIP_GADGET,5u)==ST_GADGET_SMUGGLER);
    for(i=0u;i<100u;i++)assert(st_enc_catalog_roll(ST_OPP_ROLL_GADGET,i)<ST_BUYABLE_GADGETS);
    assert(st_game_buy_equipment(&game,ST_EQUIP_GADGET,ST_GADGET_FUEL_COMPACTOR)==ST_TRADE_UNAVAILABLE);
    for(i=0u;i<ST_POLITICS;i++){
        trial=game;
        trial.galaxy.systems[world].market.politics=i;
        trial.galaxy.systems[world].market.tech=i?7u:4u;
        shop=trial;
        assert(st_game_equipment_buy_status(&trial,ST_EQUIP_GADGET,ST_GADGET_SMUGGLER)==ST_TRADE_UNAVAILABLE);
        assert(st_game_buy_equipment(&trial,ST_EQUIP_GADGET,ST_GADGET_SMUGGLER)==ST_TRADE_UNAVAILABLE);
        assert(!memcmp(&trial,&shop,sizeof(trial)));
    }
    shop=game;trial=game;trial.gadget[0]=ST_GADGET_EXTRA_BAYS;
    assert(st_game_buy_equipment(&trial,ST_EQUIP_GADGET,ST_GADGET_SMUGGLER)==ST_TRADE_NO_SLOT);
    assert(st_ach_live_equip(&game,ST_EQUIP_GADGET,ST_GADGET_SMUGGLER)==ST_TRADE_OK);
    assert(game.credits==50000UL-200UL*(100u-game.trader_skill));
    assert(st_game_cargo_bays(&game)==17u && game.gadget[0]==ST_GADGET_SMUGGLER);
    assert(!st_game_ship_transfer_mask(&game,ST_SHIP_GRASSHOPPER));
    trial=game;trial.ship_type=ST_SHIP_GRASSHOPPER;
    assert(st_game_buy_equipment(&trial,ST_EQUIP_GADGET,ST_GADGET_SMUGGLER)==ST_TRADE_UNAVAILABLE);
    trial.gadget[1]=ST_GADGET_FUEL_COMPACTOR;
    assert(st_game_ship_transfer_mask(&trial,ST_SHIP_GNAT)==(1u<<ST_EQUIP_GADGET));
    trial=game;trial.cargo[0]=16u;
    assert(st_game_sell_equipment(&trial,ST_EQUIP_GADGET,0u)==ST_TRADE_NO_SPACE);
    trial.cargo[0]=15u;
    assert(st_game_equipment_sell_quote(&trial,ST_EQUIP_GADGET,0u,&refund)==ST_TRADE_OK && refund==15000u);
    assert(st_game_sell_equipment(&trial,ST_EQUIP_GADGET,0u)==ST_TRADE_OK && st_game_cargo_bays(&trial)==15u);
    assert(st_ach_live_save(&game,&scores) && st_ach_live_load(&loaded)==ST_RESTORE_OK);
    assert(!memcmp(&game,&loaded,sizeof(game)));
    memcpy(before,ram,sizeof(ram));
    trial=game;trial.gadget[1]=ST_GADGET_SMUGGLER;
    assert(!st_ach_live_save(&trial,&scores) && !memcmp(before,ram,sizeof(ram)));
    trial=game;trial.career_extension[ST_NG_CAREER_BYTE]=0u;
    assert(!st_ach_live_save(&trial,&scores) && !memcmp(before,ram,sizeof(ram)));
    index^=1u;
    ram[0][ST_SAVE_PROGRESS_OFFSET(index)+4u]=0u;
    seal(ram[0]+index*ST_SAVE_SLOT_BYTES);
    assert(st_ach_live_load(&loaded)==ST_RESTORE_RECOVERED && !memcmp(&shop,&loaded,sizeof(shop)));
    select_player(1u);assert(!st_ach_live_create(&trial,98014u,2u,bonus,"LOCKED"));
    /* No route ticks or arrival repairs. Verify the exact draw count for
     * every die result, including rejected samples in the bounded RNG. */
    game.encounter.kind=ST_ENC_POLICE;game.encounter.active=1u;
    game.encounter.session.phase=ST_ENC_ACTIVE;
    trial=game;
    assert(st_game_encounter_action(&trial,ST_ENC_ACTION_INSPECT)==ST_ENC_OUTCOME_CLEARED);
    assert(trial.galaxy.rng_state==game.galaxy.rng_state);
    game.cargo[ST_GOOD_BLASTERS]=game.cargo[ST_GOOD_CRYSTALS]=1u;
    game.cost_basis[ST_GOOD_BLASTERS]=123u;game.cost_basis[ST_GOOD_CRYSTALS]=456u;
    for(seed=1u;seed<20000u && count<100u;seed++){
        uint16_t die;
        game.galaxy.rng_state=seed*2654435761UL;
        trial=game;die=st_random(&trial.galaxy,100u);
        if(seen[die])continue;
        ++count;seen[die]=1u;a=trial.galaxy.rng_state;
        trial=game;
        assert(st_game_encounter_needs_confirmation(&trial,ST_ENC_ACTION_INSPECT));
        fine=st_game_inspection_fine(&trial);
        assert(fine && st_game_can_conceal(&trial) && !memcmp(&game,&trial,sizeof(game)));
        assert(st_game_encounter_action(&trial,ST_ENC_ACTION_INSPECT)==
               (die<95u?ST_ENC_OUTCOME_CLEARED:ST_ENC_OUTCOME_SEIZED));
        assert(trial.galaxy.rng_state==a && trial.gadget[0]==ST_GADGET_SMUGGLER);
        assert(trial.credits==game.credits-(die<95u?0u:fine));
        assert(trial.police_score==game.police_score+(die<95u?1:-1));
        assert(st_game_hold(&trial)==(die<95u?2u:0u));
        assert(trial.cost_basis[ST_GOOD_BLASTERS]==(die<95u?123u:0u));
        assert(trial.cost_basis[ST_GOOD_CRYSTALS]==(die<95u?456u:0u));
        if(die==94u){
            STAchAction action;
            trial=game;trial.cargo_quests.reactor=1u;
            memset(&state,0,sizeof(state));state.cargo_proof=3u;
            st_ach_action_capture(&action,&trial,ST_ACH_ACT_ENCOUNTER,0u);
            assert(st_game_encounter_action(&trial,ST_ENC_ACTION_INSPECT)==ST_ENC_OUTCOME_REACTOR_ONLY);
            st_ach_action_commit(&state,&action,&trial,1u,ST_ENC_OUTCOME_REACTOR_ONLY,0);
            assert(!trial.cargo_quests.reactor && st_game_hold(&trial)==2u && state.cargo_proof==3u);
            trial=game;trial.cargo[ST_GOOD_BLASTERS]=trial.cost_basis[ST_GOOD_BLASTERS]=0u;
            assert(st_game_encounter_action(&trial,ST_ENC_ACTION_INSPECT)==ST_ENC_OUTCOME_CLEARED);
            assert(st_game_hold(&trial)==1u && trial.galaxy.rng_state==a);
        }
    }
    assert(count==100u);
    trial=game;trial.wild.status=1u;
    assert(!st_game_can_conceal(&trial));
    assert(st_game_encounter_action(&trial,ST_ENC_ACTION_INSPECT)==ST_ENC_OUTCOME_ARRESTED && !trial.wild.status);
    for(i=0u;i<2u;i++){
        trial=game;
        if(i)trial.gadget[0]=-1;
        else trial.cargo[ST_GOOD_CRYSTALS]++;
        assert(st_game_encounter_action(&trial,ST_ENC_ACTION_INSPECT)==ST_ENC_OUTCOME_SEIZED);
        assert(!st_game_hold(&trial) && trial.galaxy.rng_state==game.galaxy.rng_state);
    }
    puts("PASS: NG+ hold in a generated Anarchy shop, selected profile recovery, all 100 inspection rolls, overflow, Wild and reactor");
}
static void test_ng_names(void){
    static const uint8_t classic[4]={5,5,5,5},bonus[4]={6,5,5,5};
    static const char *const names[]={"ALICE VALE","BEN VALE","CASEY VALE"};
    STNGScores ranks;
    uint8_t i;
    memset(ram,0,sizeof(ram));select_player(0u);st_scores_clear(&scores);
    assert(st_ach_live_create(&game,98201u,3u,classic,"FIRST"));
    assert(st_ach_live_save(&game,&scores));scenario_win();
    /* Retirements leave no legacy entry. After replacement the NG+ board
     * is the only place that retains these three commanders. */
    for(i=0u;i<ST_SCORE_HIGHSCORES;i++){
        assert(st_ach_live_create(&game,98202u+i,4u,bonus,names[i]));
        assert(st_ach_live_save(&game,&scores));
        assert(st_ach_live_finish(&game,&scores,ST_CAREER_RETIRED));
        assert(st_ach_live_save(&game,&scores));
    }
    assert(st_ach_live_create(&game,98206u,3u,classic,"NEXT"));
    for(i=0u;i<2u;i++){
        assert(st_ach_live_save(&game,&scores) && st_ach_live_load(&game)==ST_RESTORE_OK);
        assert(st_sram_load_ng_scores(&ranks) && ranks.entries[2].score.name[0]);
        memcpy(before,ram,sizeof(ram));
        assert(st_save_name_used_slots(ram[0],"alice vale"));
        assert(st_save_name_used_slots(ram[0],"Ben Vale"));
        assert(st_save_name_used_slots(ram[0],"CASEY VALE"));
        assert(!st_save_name_used_slots(ram[0],"BEN") && !st_save_name_used_slots(ram[1],"BEN VALE"));
        assert(!memcmp(before,ram,sizeof(ram)));
    }
    puts("PASS: NG+ names stay reserved in both copies of the selected profile after replacement");
}
/* The embargo is a port export policy, not an orbital restriction. */
static void test_port_only_exports(void){
    STGame restricted,classic,trial,before_trade;
    uint8_t rule,world,good,seen,side,i;
    uint16_t quote,stock;
    uint32_t rng,credits;
    for(i=0u;i<2u;i++){
        rule=i?ST_RULE_IMPOSSIBLE_PLUS:ST_RULE_EMBARGO;
        assert(st_game_new_commander_scenario(&restricted,98520u,4u,5u,5u,5u,5u,20u,rule));
        assert(st_game_new(&classic,98520u,4u));
        assert(!memcmp(restricted.galaxy.systems,classic.galaxy.systems,sizeof(classic.galaxy.systems)));
        seen=0u;
        for(world=0u;world<ST_SYSTEMS;world++){
            restricted.current=classic.current=world;
            st_game_quotes(&restricted);st_game_quotes(&classic);
            assert(restricted.galaxy.rng_state==classic.galaxy.rng_state);
            for(good=0u;good<ST_GOODS;good++){
                assert(restricted.buy_price[good]==classic.buy_price[good]);
                assert(restricted.sell_price[good]==classic.sell_price[good]);
                assert(st_game_port_buy_price(&restricted,good)==
                    (st_scenario_export(rule,restricted.galaxy.systems[world].x,good)?classic.buy_price[good]:0u));
            }
            side=restricted.galaxy.systems[world].x<ST_GALAXY_WIDTH/2u?0u:1u;
            good=side?ST_GOOD_MACHINES:ST_GOOD_ROBOTS;
            if((seen&(1u<<side)) || !restricted.buy_price[good])continue;
            seen|=(uint8_t)(1u<<side);
            trial=restricted;trial.credits=100000UL;trial.galaxy.systems[world].stock[good]=3u;
            before_trade=trial;
            assert(st_trade_screen_status(&trial,good,0u)==ST_MARKET_NO_QUOTE);
            assert(!st_trade_screen_max_quantity(&trial,good,0u));
            assert(st_game_buy(&trial,good,1u)==ST_TRADE_NONE && !memcmp(&trial,&before_trade,sizeof(trial)));
            /* The same ordinary quote remains available after criminal spread changes. */
            before_trade.galaxy.scenario=ST_RULE_CLASSIC;
            st_game_set_police_score(&trial,-6);st_game_set_police_score(&before_trade,-6);
            assert(trial.buy_price[good]==before_trade.buy_price[good] && trial.buy_price[good]);
            assert(!st_game_port_buy_price(&trial,good));
            st_game_set_police_score(&trial,0);st_game_set_police_score(&before_trade,0);
            assert(trial.buy_price[good]==before_trade.buy_price[good]);
            /* One peaceful trader has exactly two units of the blocked export. */
            memset(&trial.encounter,0,sizeof(trial.encounter));
            trial.encounter.active=1u;trial.encounter.kind=ST_ENC_TRADER;
            trial.encounter.session.opponent.kind=ST_ENC_TRADER;
            trial.encounter.session.opponent.ship.ship_type=ST_SHIP_GNAT;
            memset(trial.encounter.session.opponent.gadget,-1,sizeof(trial.encounter.session.opponent.gadget));
            trial.encounter.session.opponent.cargo[good]=2u;
            before_trade=trial;before_trade.galaxy.scenario=ST_RULE_CLASSIC;
            assert(st_game_choose_orbit_offer(&trial,0u)==ST_ENC_ACTION_BUY);
            assert(st_game_choose_orbit_offer(&before_trade,0u)==ST_ENC_ACTION_BUY);
            trial.encounter.orbit_offer=before_trade.encounter.orbit_offer=ST_ENC_ACTION_BUY;
            quote=st_game_encounter_quote(&trial,ST_ENC_ACTION_BUY,good);
            assert(quote && quote==st_game_encounter_quote(&before_trade,ST_ENC_ACTION_BUY,good));
            assert(st_game_encounter_trade_limit(&trial,ST_ENC_ACTION_BUY,good)==2u);
            credits=trial.credits;rng=trial.galaxy.rng_state;stock=trial.galaxy.systems[world].stock[good];
            assert(st_game_encounter_trade_amount(&trial,ST_ENC_ACTION_BUY,good,2u)==ST_ENC_OUTCOME_TRADED);
            assert(trial.cargo[good]==2u && trial.cost_basis[good]==2UL*quote);
            assert(trial.credits==credits-2UL*quote && trial.galaxy.rng_state==rng);
            assert(!trial.encounter.active && trial.galaxy.systems[world].stock[good]==stock);
            assert(!st_game_port_buy_price(&trial,good));
        }
        assert(seen==3u); /* both western Robots and eastern Machines */
    }
    puts("PASS: both embargo modes preserve exact raw quotes and RNG across 120 worlds, block port exports and allow actual orbital purchases in both regions");
}
static void test_live_scenarios(void){
    static const uint8_t skills[4]={5u,5u,5u,5u};
    STGame control;STNGScores ranks;STAchView view;uint8_t seen=0u,r,prev,origin,bits[ST_MAP_REACHABLE_BYTES],world,good,choices,level,offer;unsigned i,d;
    STOpponentParams params={0};
    memset(ram,0,sizeof(ram));select_player(0u);st_scores_clear(&scores);
    assert(st_game_new(&game,98500u,3u));control=game;
    memcpy(before,ram,sizeof(ram));
    assert(st_ach_live_setup_options(&level,&choices)==20u && level==3u && choices==1u);
    for(i=1u;i<ST_SETUP_CHOICE_COUNT;i++){
        offer=255u;assert(!st_ach_live_setup_preview(i,98501u,&offer) && offer==255u);
    }
    assert(!memcmp(before,ram,sizeof(ram)));
    assert(!st_ach_live_create_mode(&game,98501u,3u,skills,"LOCKED",2u,0u));
    assert(!memcmp(&game,&control,sizeof(game)));
    assert(st_ach_live_create(&game,98501u,3u,skills,"CLASSIC"));assert(st_ach_live_save(&game,&scores));scenario_win();
    assert(!st_ach_live_create_mode(&game,98502u,4u,skills,"PLUS LOCKED",3u,0u));
    assert(!st_ach_live_create_mode(&game,98502u,3u,skills,"NETWORK LOCKED",1u,ST_RULE_NETWORK));
    assert(st_ach_live_setup_options(&level,&choices)==21u && level==4u && choices==3u);
    assert(st_ach_setup_next(choices,ST_SETUP_CLASSIC,1u)==ST_SETUP_HARD_PLUS);
    assert(st_ach_setup_next(choices,ST_SETUP_HARD_PLUS,1u)==ST_SETUP_CLASSIC);
    assert(st_ach_setup_next(choices,ST_SETUP_CLASSIC,0u)==ST_SETUP_HARD_PLUS);
    assert(st_ach_setup_level(ST_SETUP_HARD_PLUS,4u)==3u && st_ach_setup_level(ST_SETUP_IMP_PLUS,0u)==4u);
    assert(st_ach_setup_level(ST_SETUP_EMBARGO,2u)==2u);
    assert(st_ach_setup_mode(ST_SETUP_CLASSIC)==0u && st_ach_setup_mode(ST_SETUP_HARD_PLUS)==2u &&
           st_ach_setup_mode(ST_SETUP_IMP_PLUS)==3u && st_ach_setup_mode(ST_SETUP_NETWORK)==1u);
    /* Three confirmed starts discover all core modes without repeats.
     * Retiring each run must still permit a fourth Hard+ attempt. */
    for(i=0u;i<4u;i++){
        memcpy(before,ram,sizeof(ram));control=game;
        assert(st_ach_live_setup_options(&level,&choices)==21u && choices==(3u|(seen<<3)));
        assert(st_ach_live_setup_preview(ST_SETUP_HARD_PLUS,98510u+i,&offer));
        assert(st_ach_live_setup_preview(ST_SETUP_HARD_PLUS,98510u+i,&r) && r==offer);
        assert(!memcmp(before,ram,sizeof(ram)) && !memcmp(&control,&game,sizeof(game)));
        assert(!st_ach_live_create_mode(&game,98510u+i,3u,skills,"WRONG OFFER",2u,offer==1u?2u:1u));
        assert(!memcmp(before,ram,sizeof(ram)) && !memcmp(&control,&game,sizeof(game)));
        assert(st_ach_live_create_mode(&game,98510u+i,3u,skills,"HARD PLUS",2u,offer));r=game.galaxy.scenario;
        assert(r==offer);
        assert(r && r<=ST_RULE_POLICE && !(r&(r-1u)));
        if(i<3u)assert(!(seen&r));
        seen|=r;
        assert(st_ach_live_save(&game,&scores));assert(st_ach_live_load(&loaded)==ST_RESTORE_OK);
        assert(loaded.galaxy.scenario==r && !memcmp(&loaded,&game,sizeof(game)));
        assert(st_sram_read_achievements(&state) && state.mode==2u && state.modifier_mask==r);
        /* Even valid achievements cannot be paired with another engine rule. */
        control=game;control.galaxy.scenario=0u;memcpy(before,ram,sizeof(ram));
        assert(!st_sram_save_achievement_profile(0u,&control,&scores,&state));assert(!memcmp(before,ram,sizeof(ram)));
        assert(st_ach_live_finish(&game,&scores,ST_CAREER_RETIRED));assert(st_ach_live_save(&game,&scores));
        assert(st_save_result_best(ram[0])==(i<3u?ST_BEST_FIRST:ST_BEST_TIED));
    }
    assert(seen==7u);
    assert(st_ach_live_create_mode(&game,98520u,3u,skills,"EMBARGO",1u,ST_RULE_EMBARGO));
    assert(st_game_new(&control,98520u,3u));
    assert(game.galaxy.scenario==ST_RULE_EMBARGO && !control.galaxy.scenario);
    assert(!memcmp(game.galaxy.systems,control.galaxy.systems,sizeof(game.galaxy.systems)));
    assert(game.galaxy.rng_state==control.galaxy.rng_state);
    /* Compare refreshed quotes on every actual high-tech world. The embargo
     * must not alter any import price, stock, other export or RNG draw. */
    for(world=0u;world<ST_SYSTEMS;world++){
        game.current=control.current=world;st_game_quotes(&game);st_game_quotes(&control);
        assert(game.galaxy.rng_state==control.galaxy.rng_state);
        for(good=0u;good<ST_GOODS;good++){
            assert(game.sell_price[good]==control.sell_price[good]);
            assert(game.buy_price[good]==control.buy_price[good]);
            assert(st_game_port_buy_price(&game,good)==(st_scenario_export(ST_RULE_EMBARGO,game.galaxy.systems[world].x,good)?control.buy_price[good]:0u));
        }
    }
    /* An attempted blocked export remains blocked even with a stale quote. */
    good=game.galaxy.systems[game.current].x<ST_GALAXY_WIDTH/2u?ST_GOOD_ROBOTS:ST_GOOD_MACHINES;
    game.buy_price[good]=1u;game.galaxy.systems[game.current].stock[good]=3u;control=game;
    assert(st_game_buy(&game,good,1u)==ST_TRADE_NONE && !memcmp(&game,&control,sizeof(game)));
    game.buy_price[good]=0u;
    assert(st_ach_live_save(&game,&scores));scenario_win();
    assert(live_has(&game,ST_ACH_TRADE_EMBARGO));assert(!live_has(&game,ST_ACH_PURIST));
    assert(st_sram_load_ng_scores(&ranks) && ranks.entries[0].mode==1u && ranks.entries[0].scenario==ST_RULE_EMBARGO);
    assert(st_ach_live_setup_options(&level,&choices)==22u && choices==63u);
    assert(st_ach_live_setup_preview(ST_SETUP_IMP_PLUS,98521u,&offer) && !offer);
    assert(st_ach_setup_next(choices,ST_SETUP_HARD_PLUS,1u)==ST_SETUP_IMP_PLUS);
    assert(st_ach_live_setup_preview(ST_SETUP_EMBARGO,98521u,&offer) && offer==ST_RULE_EMBARGO);
    assert(st_ach_live_create_mode(&game,98521u,4u,skills,"ULTIMATE",3u,0u));
    assert(game.galaxy.scenario==ST_RULE_IMPOSSIBLE_PLUS && st_ach_live_save(&game,&scores));
    assert(st_ach_live_load(&loaded)==ST_RESTORE_OK && loaded.galaxy.scenario==ST_RULE_IMPOSSIBLE_PLUS);
    scenario_win();assert(live_has(&game,ST_ACH_IMPOSSIBLE_PLUS));
    /* Network unlock evidence is granted by the actual observer, not just
     * the presence of a wormhole. This fixture isolates the earned flag. */
    assert(st_sram_read_achievements(&state));st_ach_record(&state,ST_ACH_EXPERIMENT);
    assert(st_sram_save_achievement_profile(0u,&game,&scores,&state));
    assert(st_ach_live_setup_options(&level,&choices)==23u && choices==127u);
    assert(st_ach_live_setup_preview(ST_SETUP_NETWORK,98522u,&offer) && offer==ST_RULE_NETWORK);
    assert(st_ach_setup_next(choices,ST_SETUP_CLASSIC,0u)==ST_SETUP_NETWORK);
    assert(st_ach_live_create_mode(&game,98522u,3u,skills,"NETWORK",1u,ST_RULE_NETWORK));
    origin=game.galaxy.wormholes[0];prev=game.galaxy.wormholes[ST_WORMHOLES-1u];game.current=origin;game.fuel=0u;
    control=game;control.galaxy.scenario=0u;
    assert(st_is_wormhole_route(&game.galaxy,origin,prev) && !st_is_wormhole_route(&control.galaxy,origin,prev));
    assert(st_map_is_reachable(&game,prev) && !st_map_is_reachable(&control,prev));
    assert(st_map_reachable_set(&game,bits)==2u && (bits[prev>>3]&(1u<<(prev&7u))));
    assert(st_reachable_count(&game.galaxy,origin,0u)==2u);
    assert(st_map_next_target(&game,prev?prev-1u:ST_SYSTEMS-1u,1u)==prev);
    assert(st_map_next_target(&game,prev+1u==ST_SYSTEMS?0u:prev+1u,0u)==prev);
    /* Actual encounter generator gets an extra ship trial only for eligible
     * opponents. Police-state population rules do not alter zero-police worlds. */
    params.kind=ST_ENC_PIRATE;params.difficulty=3u;params.player_worth=100000u;
    for(i=0u;i<ST_POLITICS;i++){
        uint16_t classic;
        params.politics=i;params.scenario=0u;classic=st_enc_ship_trials(&params);
        params.scenario=ST_RULE_WARZONE;assert(st_enc_ship_trials(&params)==classic+(st_politics[i].pirates>=4u));
    }
    for(d=0u;d<=7u;d++){
        assert(st_scenario_pirates(ST_RULE_POLICE,d)==d/2u);
        assert(st_scenario_police(ST_RULE_POLICE,d)==(d?(d>=5u?7u:d+2u):0u));
    }
    select_player(1u);assert(st_ach_live_setup_options(&level,&choices)==20u && choices==1u);
    assert(!st_ach_live_setup_preview(ST_SETUP_NETWORK,98522u,&offer));
    assert(st_ach_live_create(&control,98522u,3u,skills,"OTHER"));
    assert(!control.galaxy.scenario);assert(!st_ach_live_create_mode(&control,98523u,3u,skills,"LOCKED",2u,0u));
    select_player(0u);assert(st_ach_live_load(&loaded)==ST_RESTORE_OK && loaded.galaxy.scenario==ST_RULE_IMPOSSIBLE_PLUS);
    st_ach_live_view(&view,&loaded);assert(view.mode==3u || !view.active);
    puts("PASS: actual career-local NG+ rules, nonrepeating Hard+ retry, embargo quotes/purchases, network routes, scenario rankings and profile guards");
}
/* Compare every projected byte coordinate and every reachable-cycle
 * choice against the ordinary engine, including the reverse network.
 * Synthetic visited patterns test collision priority independently of
 * the separate real-command full-map completion below. */
static void test_explore_chart(void){
    STExploreChart chart;STSystem s={0};uint8_t expected[ST_EXPLORE_CELLS];
    unsigned x,y,seed,w,t,d,k,seen,near,at,kind,valid;
    for(x=0u;x<256u;x++)for(y=0u;y<256u;y++){
        s.x=(uint8_t)x;s.y=(uint8_t)y;assert(st_explore_cell(&s)==st_map_cell(&s));
    }
    for(seed=0u;seed<32u;seed++){
        assert(st_game_new(&game,98700u+seed,0u));
        game.current=game.galaxy.wormholes[seed%ST_WORMHOLES];
        game.galaxy.scenario=seed&1u?ST_RULE_NETWORK:ST_RULE_CLASSIC;
        game.fuel=(uint8_t)(seed%15u);
        memset(game.visited,0,sizeof(game.visited));
        for(w=0u;w<ST_SYSTEMS;w++)if((w+seed)%3u==0u || w==game.current)st_game_mark_visited(&game,(uint8_t)w);
        loaded=game;
        for(t=0u;t<=ST_SYSTEMS;t++){
            memset(expected,0,sizeof(expected));seen=near=0u;
            for(w=0u;w<ST_SYSTEMS;w++){
                unsigned v=!!st_game_visited(&game,(uint8_t)w),r=st_map_is_reachable(&game,(uint8_t)w);
                seen+=v;if(w==game.current)continue;
                near+=r&&!v;
                kind=r?(v?ST_EXPLORE_NEAR_SEEN:ST_EXPLORE_NEAR_NEW):(v?ST_EXPLORE_FAR_SEEN:ST_EXPLORE_FAR_NEW);
                at=st_map_cell(&game.galaxy.systems[w]);if(kind>expected[at])expected[at]=(uint8_t)kind;
            }
            at=st_map_cell(&game.galaxy.systems[game.current]);expected[at]=ST_EXPLORE_HOME;
            valid=t<ST_SYSTEMS && st_map_is_reachable(&game,(uint8_t)t);
            if(valid){unsigned a=st_map_cell(&game.galaxy.systems[t]);expected[a]=a==at?ST_EXPLORE_BOTH:ST_EXPLORE_TARGET;}
            st_explore_chart(&game,(uint8_t)t,&chart);
            assert(chart.seen==seen && chart.reachable_new==near && chart.selected_valid==valid);
            assert(chart.selected_seen==(valid && !!st_game_visited(&game,(uint8_t)t)));
            assert(!memcmp(expected,chart.cells,sizeof(expected)));
            for(d=0u;d<2u;d++){
                unsigned prev=t<ST_SYSTEMS?t:game.current,result=t;
                for(k=1u;k<=ST_SYSTEMS;k++){
                    w=(prev+ST_SYSTEMS+(d?k:ST_SYSTEMS-k))%ST_SYSTEMS;
                    if(st_map_is_reachable(&game,(uint8_t)w) && !st_game_visited(&game,(uint8_t)w)){result=w;break;}
                }
                assert(st_explore_next(&game,(uint8_t)t,(uint8_t)d)==result);
            }
        }
        assert(!memcmp(&game,&loaded,sizeof(game)));
    }
    memset(game.visited,255,sizeof(game.visited));
    st_explore_chart(&game,game.current,&chart);
    assert(chart.seen==ST_SYSTEMS && !chart.reachable_new && !chart.selected_valid);
    assert(st_explore_next(&game,game.current,1u)==game.current);
    puts("PASS: exploration projection 65,536 coordinates; 3,872 exact chart/target states, both directions and network, immutable game, all-seen no-op");
}
/* Test-only BFS to nearest unseen world. The game exposes only a single
 * reachable destination selector; it does not implement a route solver. */
static uint8_t exploration_step(const STGame *g){
    uint8_t queue[ST_SYSTEMS],first_step[ST_SYSTEMS],head=0u,tail=0u;
    unsigned w;uint8_t here;
    memset(first_step,ST_SYSTEMS,sizeof(first_step));
    queue[tail++]=g->current;first_step[g->current]=g->current;
    while(head<tail){
        here=queue[head++];
        if(here!=g->current && !st_game_visited(g,here))return first_step[here];
        for(w=0u;w<ST_SYSTEMS;w++)if(first_step[w]==ST_SYSTEMS &&
            (st_within_travel_range(&g->galaxy.systems[here],&g->galaxy.systems[w],st_game_fuel_tanks(g)) ||
             st_is_wormhole_route(&g->galaxy,here,(uint8_t)w))){
            first_step[w]=here==g->current?(uint8_t)w:first_step[here];queue[tail++]=(uint8_t)w;
        }
    }
    return ST_SYSTEMS;
}
static void test_explore_completion(void){
    unsigned count=0u;uint8_t target,need;STExploreChart chart;
    memset(ram,0,sizeof(ram));select_player(0u);st_scores_clear(&scores);
    assert(st_game_new_commander(&game,98800u,0u,10u,1u,1u,8u));
    assert(st_career_copy_name(game.commander_name,"EXPLORER"));
    /* Funded survival fixture, not an ordinary economic playthrough. No
     * visited flags, achievement bits, movement or travel outcome injected. */
    game.credits=100000UL;game.preferences|=ST_PREF_IGNORE_POLICE|ST_PREF_IGNORE_PIRATES|ST_PREF_IGNORE_TRADERS|ST_PREF_IGNORE_ORBIT;
    st_ach_live_start(&game);assert(st_ach_live_save(&game,&scores));
    st_explore_chart(&game,game.current,&chart);assert(chart.seen==1u);
    while(chart.seen<ST_SYSTEMS && count<1000u){
        need=st_game_fuel_tanks(&game)-game.fuel;if(need)assert(st_game_refuel(&game,need)==ST_TRADE_OK);
        if(game.hull<st_game_hull_max(&game))assert(st_game_repair(&game,st_game_hull_max(&game)-game.hull)==ST_TRADE_OK);
        target=exploration_step(&game);assert(target<ST_SYSTEMS && st_map_is_reachable(&game,target));
        assert(travel_legacy(target,1u));count++;
        st_explore_chart(&game,game.current,&chart);
        assert(st_ach_live_save(&game,&scores));
        assert(live_has(&game,ST_ACH_CARTOGRAPHER)==(chart.seen==ST_SYSTEMS));
    }
    assert(chart.seen==ST_SYSTEMS && !chart.reachable_new);
    assert(st_ach_live_load(&loaded)==ST_RESTORE_OK && live_has(&loaded,ST_ACH_CARTOGRAPHER));
    st_explore_chart(&loaded,loaded.current,&chart);assert(chart.seen==ST_SYSTEMS);
    select_player(1u);assert(!live_has(0,ST_ACH_CARTOGRAPHER));
    printf("PASS: funded actual travel/encounter/maintenance fixture visited 120/120 in %u voyages, durable Cartographer and profile isolation\n",count);
}
/* Exercise the original rare rolls in an equipment-eligible funded career.
 * Never write RNG, days, encounter kind, rare_seen, skills, or gear to
 * manufacture a contact. Purchases, warp, encounter and save commands are
 * the live review wrappers; the uninstrumented engine is the oracle. */
static unsigned gift_count(const STGame *g,uint8_t kind){
    unsigned n=0u,i;
    for(i=0u;i<ST_SLOTS;i++)n+=kind==ST_ENC_AHAB?g->shield[i]==1:g->weapon[i]==2;
    return n;
}
static uint8_t captain_skill(const STGame *g,uint8_t kind){
    return kind==ST_ENC_AHAB?g->commander_pilot:kind==ST_ENC_CONRAD?g->commander_engineer:g->commander_trader;
}
static unsigned skill_sum(const STGame *g){
    return (unsigned)g->commander_pilot+g->commander_fighter+g->commander_trader+g->commander_engineer;
}
static void test_rare_rewards(void){
    STGame control;
    uint32_t seed;
    unsigned voyages=0u,turns=0u,training=0u,tonics=0u,first[5]={0};
    uint8_t target,world,i,n,selected,actions[4],action,kind,result,need,distance,max;
    memset(ram,0,sizeof(ram));select_player(0u);st_scores_clear(&scores);
    /* Find a real reachable T7 port without modifying the generated map. */
    for(seed=98900UL;seed<98964UL;seed++){
        assert(st_game_new(&game,seed,0u));
        for(target=0u;target<ST_SYSTEMS;target++)if(game.galaxy.systems[target].market.tech==7u && st_map_is_reachable(&game,target))break;
        if(target<ST_SYSTEMS)break;
    }
    assert(seed<98964UL && target<ST_SYSTEMS);
    game.credits=500000UL; /* funded fixture, not a natural trading claim */
    game.preferences|=ST_PREF_IGNORE_POLICE|ST_PREF_IGNORE_PIRATES|ST_PREF_IGNORE_TRADERS|ST_PREF_IGNORE_ORBIT;
    st_ach_live_start(&game);
    assert(travel_legacy(target,1u));
    assert(st_ach_live_ship(&game,6u,0u)==ST_TRADE_OK); /* Hornet: three weapon, two shield slots */
    assert(st_ach_live_equip(&game,ST_EQUIP_WEAPON,2u)==ST_TRADE_OK);
    assert(st_ach_live_equip(&game,ST_EQUIP_WEAPON,2u)==ST_TRADE_OK);
    assert(st_ach_live_equip(&game,ST_EQUIP_SHIELD,1u)==ST_TRADE_OK);
    assert(st_rare_eligible(&game,ST_ENC_AHAB) && st_rare_eligible(&game,ST_ENC_CONRAD) && st_rare_eligible(&game,ST_ENC_HUIE));
    assert(st_ach_live_save(&game,&scores));
    memcpy(before,ram,sizeof(ram));
    while((training!=7u || tonics!=3u) && voyages<1500u){
        need=st_game_fuel_tanks(&game)-game.fuel;if(need)assert(st_game_refuel(&game,need)==ST_TRADE_OK);
        if(game.hull<st_game_hull_max(&game))assert(st_game_repair(&game,st_game_hull_max(&game)-game.hull)==ST_TRADE_OK);
        target=ST_SYSTEMS;max=0u;
        /* Seek long ordinary flights, not special RNG or forced contacts. */
        for(world=0u;world<ST_SYSTEMS;world++)if(st_map_is_reachable(&game,world) && !st_is_wormhole_route(&game.galaxy,game.current,world)){
            distance=st_travel_distance(&game.galaxy.systems[game.current],&game.galaxy.systems[world]);
            if(distance>max){target=world;max=distance;}
        }
        assert(target<ST_SYSTEMS && st_ach_live_travel(&game,target,0u,0u)==ST_TRADE_OK);voyages++;
        for(turns=0u;turns<200u && game.encounter.active && !game.game_over;turns++){
            kind=game.encounter.kind;action=255u;
            n=st_game_encounter_options(&game,actions,&selected);
            if(kind>=ST_ENC_AHAB && kind<=ST_ENC_HUIE){
                assert(game.police_score> -10 && captain_skill(&game,kind)<10u && gift_count(&game,kind));
                action=ST_ENC_ACTION_MEET;
            }else if(kind==ST_ENC_BOTTLE_OLD || kind==ST_ENC_BOTTLE_GOOD)action=ST_ENC_ACTION_DRINK;
            else{
                for(i=0u;i<n;i++)if(actions[i]==ST_ENC_ACTION_IGNORE || actions[i]==ST_ENC_ACTION_INSPECT){action=actions[i];break;}
                if(action==255u)for(i=0u;i<n;i++)if(actions[i]==ST_ENC_ACTION_FLEE){action=actions[i];break;}
            }
            for(i=0u;i<n;i++)if(actions[i]==action)break;
            assert(i<n);
            if(action==ST_ENC_ACTION_MEET || action==ST_ENC_ACTION_DRINK){
                unsigned sum=skill_sum(&game),gifts=gift_count(&game,kind);uint8_t skill=captain_skill(&game,kind);
                assert(st_ach_live_save(&game,&scores));
                assert(st_ach_live_load(&loaded)==ST_RESTORE_OK && !memcmp(&game,&loaded,sizeof(game)));
                game=loaded;control=game;
                assert(live_has(&game,ST_ACH_CAPTAIN_TRAINING)==(training!=0u));
                assert(live_has(&game,ST_ACH_OLD_TONIC)==((tonics&1u)!=0u));
                assert(live_has(&game,ST_ACH_GOOD_TONIC)==((tonics&2u)!=0u));
                assert(st_ach_live_encounter(&game,action==ST_ENC_ACTION_MEET?ST_ENC_ACTION_DRINK:ST_ENC_ACTION_MEET)==ST_ENC_OUTCOME_INVALID);
                assert(!memcmp(&control,&game,sizeof(game)));
                assert(live_has(&game,ST_ACH_CAPTAIN_TRAINING)==(training!=0u));
                assert(live_has(&game,ST_ACH_OLD_TONIC)==((tonics&1u)!=0u));
                assert(live_has(&game,ST_ACH_GOOD_TONIC)==((tonics&2u)!=0u));
                result=st_game_encounter_action(&control,action);
                assert(st_ach_live_encounter(&game,action)==result && !memcmp(&game,&control,sizeof(game)));
                if(action==ST_ENC_ACTION_MEET){
                    assert(result==ST_ENC_OUTCOME_TRAINED && !(training&(1u<<(kind-ST_ENC_AHAB))));
                    assert(gift_count(&game,kind)+1u==gifts && captain_skill(&game,kind)==(skill>=8u?10u:skill+2u));
                    training|=1u<<(kind-ST_ENC_AHAB);first[kind-ST_ENC_AHAB]=voyages;
                    assert(live_has(&game,ST_ACH_CAPTAIN_TRAINING));
                }else{
                    uint8_t good=kind==ST_ENC_BOTTLE_GOOD;
                    assert(result==(good?ST_ENC_OUTCOME_TONIC_GOOD:ST_ENC_OUTCOME_TONIC_OLD));
                    assert(!(tonics&(1u<<good)) && skill_sum(&game)==sum+(good?2u:0u));
                    tonics|=1u<<good;first[3u+good]=voyages;
                    assert(live_has(&game,good?ST_ACH_GOOD_TONIC:ST_ACH_OLD_TONIC));
                }
                assert(!st_rare_eligible(&game,kind));
            }else assert(st_ach_live_encounter(&game,action)!=ST_ENC_OUTCOME_INVALID);
        }
        assert(!game.game_over && !game.encounter.active && !game.encounter.arrival_pending && game.current==target);
        assert(st_ach_live_save(&game,&scores));
    }
    printf("rare seed %lu: voyages %u credits %lu, training %u tonic %u, first %u/%u/%u/%u/%u\n",(unsigned long)seed,voyages,(unsigned long)game.credits,training,tonics,first[0],first[1],first[2],first[3],first[4]);
    assert(training==7u && tonics==3u);
    assert(st_ach_live_load(&loaded)==ST_RESTORE_OK && live_has(&loaded,ST_ACH_CAPTAIN_TRAINING) && live_has(&loaded,ST_ACH_GOOD_TONIC) && live_has(&loaded,ST_ACH_OLD_TONIC));
    assert(!memcmp(ram[1],before[1],3u*ST_SAVE_RAM_BANK_BYTES));
    select_player(1u);assert(!live_has(0,ST_ACH_CAPTAIN_TRAINING) && !live_has(0,ST_ACH_GOOD_TONIC) && !live_has(0,ST_ACH_OLD_TONIC));
    puts("PASS: three naturally rolled captain meetings and both bottle rewards, real purchases and accepted commands, exact uninstrumented parity, active-contact cold restore and durable profile isolation");
}

STGame st_main_game;
STHighScores st_main_scores;
uint8_t st_main_saved_game_status;
uint8_t st_sram_load_scores(STHighScores *out){
    return st_save_load_scores_slots(out,ram[st_sram_selected_slot()]);
}
static void test_lifetime_replacement(void){
    static const uint8_t skills[]={5,5,5,5};
    STProfileCarry profile;
    memset(ram,0,sizeof(ram));
    select_player(0u);
    st_scores_clear(&st_main_scores);
    assert(st_ach_live_create(&st_main_game,98201u,2u,skills,"FIRST"));
    st_lifetime_increment(&st_main_game,ST_VOYAGES);
    st_lifetime_increment(&st_main_game,ST_SHIPS_BOUGHT);
    st_lifetime_sale(&st_main_game,105u,25u);
    memset(st_main_game.career_extension+3,42,13u);
    assert(st_ach_live_save(&st_main_game,&st_main_scores));
    st_lifetime_increment(&st_main_game,ST_VOYAGES); /* abandoned, unsaved */
    st_main_saved_game_status=ST_SAVE_ACTIVE;
    st_profile_capture(&profile);
    assert(st_ach_live_create(&st_main_game,98202u,2u,skills,"SECOND"));
    st_profile_apply(&profile);
    assert(st_ach_live_save(&st_main_game,&st_main_scores));
    assert(st_ach_live_load(&loaded)==ST_RESTORE_OK);
    assert(st_lifetime_read(&loaded,ST_VOYAGES)==1u && st_lifetime_read(&loaded,ST_SHIPS_BOUGHT)==1u);
    assert(st_lifetime_read(&loaded,ST_MARGIN)==80u);
    for(uint8_t i=3u;i<sizeof(loaded.career_extension);i++)assert(!loaded.career_extension[i]);
    select_player(1u);
    st_main_saved_game_status=ST_SAVE_EMPTY;
    st_profile_capture(&profile);
    assert(st_ach_live_create(&st_main_game,98203u,2u,skills,"THIRD"));
    st_profile_apply(&profile);
    assert(!st_lifetime_read(&st_main_game,ST_VOYAGES) && !st_lifetime_read(&st_main_game,ST_MARGIN));
    puts("PASS: lifetime totals follow the last checkpoint of the selected player only");
}
static void test_frontier_profile(void){
    static const uint8_t skills[]={5,5,5,5};
    STGame *g=&st_main_game;
    STProfileCarry profile;
    STFrontierRecord preview;
    STProfileProgress progress;
    STHighScores old;
    STNGScores ranks;
    uint8_t i;
    memset(ram,0,sizeof(ram));
    select_player(0u);
    st_scores_clear(&scores);
    assert(st_ach_live_create(g,98201u,2u,skills,"FIRST"));
    assert(st_ach_live_save(g,&scores));
    assert(!st_sram_frontier_menu(&preview));
    g->campaign.moon_bought=1u;g->current=ST_EVENT_UTOPIA;g->days=130u;
    assert(st_ach_live_finish(g,&scores,ST_CAREER_CHARTERED));
    assert(st_ach_live_save(g,&scores));
    assert(st_sram_frontier_menu(&preview) && !preview.attempted);
    old=scores;
    assert(st_ach_live_create(g,98202u,4u,skills,"SURVEY"));
    assert(!st_front_begin(g,F_PATH,1u));
    assert(st_ach_live_save(g,&scores));
    assert(!st_front_act(g,F_INVESTIGATE));g->current=g->frontier.gate;
    assert(!st_front_act(g,F_PUBLISH));assert(!st_front_fly(g,F_HAVEN));
    assert(!st_front_act(g,F_COMMIT));assert(!st_front_fly(g,F_VALE));
    assert(!st_front_act(g,F_SITE));assert(!st_front_fly(g,F_CAIRN));
    assert(!st_front_act(g,F_SITE));assert(!st_front_act(g,F_SITE));
    assert(!st_front_fly(g,F_SPIRE));assert(!st_front_act(g,F_TREATY));
    assert(!st_front_fly(g,F_DAWN));assert(!st_front_act(g,F_DECIDE));
    assert(st_ach_live_save(g,&scores));
    assert(st_ach_live_load(g)==ST_RESTORE_OK && g->frontier.record.clears==1u);
    assert(st_sram_load_progress(&progress) && progress.completed==1u && progress.moon_victories==1u);
    memcpy(before,ram,sizeof(ram));
    assert(st_sram_frontier_menu(&preview) && preview.clears==1u);
    assert(!memcmp(before,ram,sizeof(ram)) && !enabled);
    assert(st_ach_live_budget(&i)==21u);
    /* A later actual Utopia win is still a moon, without Purist or leaderboard credit. */
    assert(!st_front_fly(g,F_SPIRE));assert(!st_front_fly(g,F_CAIRN));
    assert(!st_front_fly(g,F_HAVEN));assert(!st_front_fly(g,F_CORE));
    g->campaign.moon_bought=1u;g->current=ST_EVENT_UTOPIA;g->days=148u;
    assert(st_ach_live_finish(g,&scores,ST_CAREER_CHARTERED));
    assert(st_ach_live_save(g,&scores) && st_ach_live_save(g,&scores));
    assert(st_sram_load_progress(&progress) && progress.completed==2u && progress.moon_victories==2u);
    assert(!live_has(g,ST_ACH_PURIST));
    assert(!memcmp(&scores,&old,sizeof(old)));
    assert(st_sram_load_ng_scores(&ranks) && !ranks.entries[0].score.name[0]);
    st_main_saved_game_status=ST_SAVE_RESULT;
    st_profile_capture(&profile);
    assert(st_ach_live_create(g,98203u,0u,skills,"RELIEF"));
    st_profile_apply(&profile);
    assert(!g->frontier.charter && g->frontier.record.results==1u);
    assert(st_ach_live_save(g,&scores));
    st_main_saved_game_status=ST_SAVE_ACTIVE;
    st_profile_capture(&profile);
    assert(st_ach_live_create(g,98204u,0u,skills,"SECOND"));
    st_profile_apply(&profile);
    assert(!st_front_begin(g,F_LIFE,2u));
    assert(!st_front_act(g,F_INVESTIGATE));g->current=g->frontier.gate;
    assert(!st_front_act(g,F_PUBLISH));assert(!st_front_fly(g,F_HAVEN));
    assert(!st_front_fit(g,F_SURVEY,1u) && g->credits==200u);
    assert(st_ach_live_save(g,&scores));
    assert(st_ach_live_load(g)==ST_RESTORE_OK && st_game_has_gadget(g,F_SURVEY));
    assert(st_front_fit(g,F_CRADLE,1u)==F_LOCKED);
    for(i=1u;i<ST_SAVE_CAREERS;i++){
        select_player(i);st_main_saved_game_status=ST_SAVE_EMPTY;
        st_profile_capture(&profile);
        assert(!st_front_license(&profile.frontier,F_SURVEY));
        assert(!st_sram_frontier_menu(&preview) && !preview.clears);
        assert(!st_save_has_slots(ram[i]));
    }
    puts("PASS: Frontier persists across Classic, protects ranks, buys licensed gear and counts only real moons");
}
int main(void){
    unsigned slot,good;STAchAction action;
    st_sram_restore_selected_slot();assert(st_sram_selected_slot()==0u && !enabled);
    st_scores_clear(&scores);
    assert(!st_sram_select_slot(ST_SAVE_CAREERS));
    /* A genuinely empty selected profile earns training without a fake
     * STGame, rankings, or a CRC career record. Save adoption is automatic. */
    select_player(2u);
    assert(!st_sram_training_complete(1u) && !enabled);
    assert(st_sram_training_complete(2u) && !enabled);
    assert(!st_save_has_slots(ram[2]));
    memset(&state,0xff,sizeof(state));
    assert(st_sram_read_achievements(&state) && st_ach_has(state.profile,ST_ACH_FLIGHT_SCHOOL));
    assert(!st_ach_has(state.career,ST_ACH_FLIGHT_SCHOOL) && st_ach_state_valid(&state));
    memcpy(before,ram,sizeof(ram));
    assert(st_sram_training_complete(2u) && !memcmp(before,ram,sizeof(ram)));
    select_player(1u);assert(!st_sram_read_achievements(&state));
    select_player(2u);assert(st_sram_read_achievements(&state));
    assert(st_game_new(&game,94999u,0u));memset(&state,0,sizeof(state));
    assert(st_ach_capture_start(&state,&game,20u));
    assert(st_sram_save_achievement_profile(2u,&game,&scores,&state));
    assert(st_ach_has(state.profile,ST_ACH_FLIGHT_SCHOOL));
    assert(st_save_load_achievements(&first,ram[2]) && st_ach_equal(&first,&state));
    /* The journal is independent of career rollback, but a single bit
     * corruption in an empty journal cannot fabricate an award. */
    memset(ram[2],0,sizeof(ram[2]));ram[2][ST_SRAM_TRAINING_OFFSET]=0xa4u;
    assert(!st_sram_read_achievements(&state));
    memset(ram[2],0,sizeof(ram[2]));
    select_player(0u);
    for(slot=0u;slot<ST_SAVE_CAREERS;slot++){
        select_player((uint8_t)slot);memset(&state,0xff,sizeof(state));
        assert(!st_sram_read_achievements(&state) && !enabled && st_ach_state_valid(&state));
        memset(&state,0xff,sizeof(state));
        assert(st_sram_load_achievement_profile(&loaded,&state)==ST_RESTORE_FAILED && !enabled && st_ach_state_valid(&state));
        assert(st_game_new(&game,95000u+slot,0u));assert(st_ach_capture_start(&state,&game,20u));
        assert(st_career_copy_name(game.commander_name,"SRAM TEST"));
        memcpy(before,ram,sizeof(ram));
        assert(st_sram_save_achievement_profile((uint8_t)slot,&game,&scores,&state) && !enabled);first=state;
        for(good=0u;good<ST_SAVE_CAREERS;good++)if(good!=slot)assert(!memcmp(before[good],ram[good],sizeof(ram[good])));
        if(slot&1u)st_ach_training_complete(&state);
        else{
            for(good=0u;good<ST_GOODS;good++){
                st_ach_action_capture(&action,&game,ST_ACH_ACT_BUY,(uint8_t)good);
                if(st_game_buy(&game,(uint8_t)good,1u)==ST_TRADE_OK)break;
            }
            assert(good<ST_GOODS);st_ach_action_commit(&state,&action,&game,1u,0u,0);
        }
        assert(st_sram_save_achievement_profile((uint8_t)slot,&game,&scores,&state));second=state;
        assert(st_sram_load_achievement_profile(&loaded,&state)==ST_RESTORE_OK && !enabled);
        assert(!memcmp(&game,&loaded,sizeof(game)) && st_ach_equal(&state,&second));
        memcpy(before,ram,sizeof(ram));
        assert(!st_sram_save_achievement_profile((uint8_t)((slot+1u)%ST_SAVE_CAREERS),&game,&scores,&state) && !enabled);
        assert(!memcmp(before,ram,sizeof(ram)));
        state.starting_budget=26u;
        assert(!st_sram_save_achievement_profile((uint8_t)slot,&game,&scores,&state) && !enabled);
        assert(!memcmp(before,ram,sizeof(ram)));state=second;
        /* Torn publication: both the game and achievements come from copy A. */
        ram[slot][ST_SAVE_SLOT_BYTES+3u]=0u;
        assert(st_sram_load_achievement_profile(&loaded,&state)==ST_RESTORE_OK && st_ach_equal(&state,&first));
        memcpy(ram[slot],before[slot],sizeof(ram[slot]));
        /* CRC-valid, impossible starting budget. Reject B and retire its marker,
         * with no new CRC check/selection to read the achievement state. */
        ram[slot][ST_SAVE_ACH_OFFSET(1u)+ST_ACH_STATE_BYTES-2u]=26u;seal(ram[slot]+ST_SAVE_SLOT_BYTES);
        assert(st_save_slot_valid(ram[slot]+ST_SAVE_SLOT_BYTES,0));
        assert(st_sram_load_achievement_profile(&loaded,&state)==ST_RESTORE_RECOVERED && !enabled);
        assert(st_ach_equal(&state,&first) && !st_save_slot_valid(ram[slot]+ST_SAVE_SLOT_BYTES,0));
        assert(st_sram_read_achievements(&state) && st_ach_equal(&state,&first));
        /* Re-publish after recovery using the real adapter. */
        state=second;assert(st_sram_save_achievement_profile((uint8_t)slot,&game,&scores,&state));
        assert(st_sram_load_achievement_profile(&loaded,&state)==ST_RESTORE_OK && !memcmp(&loaded,&game,sizeof(game)));
    }
    for(slot=0u;slot<ST_SAVE_CAREERS;slot++){
        select_player((uint8_t)slot);assert(st_sram_read_achievements(&state) && !enabled);
        assert(st_ach_has(state.profile,ST_ACH_FLIGHT_SCHOOL)==(slot&1u));
        assert(st_ach_has(state.profile,ST_ACH_OPEN_BUSINESS)==!(slot&1u));
        if(slot&1u){
            unsigned prior_chimes=chimes;
            /* A CRC-protected award needs no token repair and stays silent.
             * In particular, replay cannot fail because a repair was rejected. */
            assert(!ram[slot][ST_SRAM_TRAINING_OFFSET]);
            memcpy(before,ram,sizeof(ram));
            assert(st_ach_live_load(&loaded)==ST_RESTORE_OK);
            assert(st_ach_live_training()==ST_ACH_TRAINING_ALREADY);
            assert(!enabled && chimes==prior_chimes && !memcmp(before,ram,sizeof(ram)));
            assert(live_has(&loaded,ST_ACH_FLIGHT_SCHOOL));
        }
    }
    /* Test the actual game-facing review runtime, not the isolated observer. */
    memset(ram,0,sizeof(ram));select_player(0u);
    {STAchView view,notice_view;STAchNotice notice={0};unsigned tick;
     st_ach_live_view(&view,0);assert(view.profile_only && !view.active && !view.earned[0]);
     assert(st_ach_live_training()==ST_ACH_TRAINING_NEW && chimes==1u);
     memcpy(before,ram,sizeof(ram));
     assert(st_ach_live_training()==ST_ACH_TRAINING_ALREADY && chimes==1u);
     assert(!memcmp(before,ram,sizeof(ram)));
     st_ach_live_view(&view,0);assert(view.earned[0]==1u && view.profile_only && !view.active);
     assert(!st_save_has_slots(ram[0]));
     assert(st_game_new(&game,95600u,0u));st_ach_live_start(&game);
     assert(st_ach_live_save(&game,&scores));
     /* Pending journal completion is offered only from a durable profile. */
     notice_wait(&notice,&notice_view);assert(notice.toast.count==1u && notice.toast.ids[0]==ST_ACH_FLIGHT_SCHOOL);
     notice_finish(&notice,&notice_view);assert(st_ach_live_save(&game,&scores));
     assert(st_ach_live_trade(&game,ST_GOODS,1u,0u)!=ST_TRADE_OK);
     memcpy(before,ram,sizeof(ram));
     st_ach_live_view(&view,0);assert(view.profile_only && !view.active);
     st_ach_live_view(&view,&game);assert(view.earned[0]==1u && view.active && !view.profile_only);
     assert(!memcmp(before,ram,sizeof(ram))); /* Context never loads/publishes a career. */
     for(good=0u;good<ST_GOODS;good++)if(st_ach_live_trade(&game,(uint8_t)good,1u,0u)==ST_TRADE_OK)break;
     assert(good<ST_GOODS);
     st_ach_live_view(&view,&game);assert(view.earned[0]==5u);
     st_ach_live_view(&view,0);assert(view.earned[0]==1u); /* title shows only durable facts */
     /* Unsaved market awards must not start a notice, even after quiet time. */
     for(tick=0u;tick<2u*ST_ACH_NOTICE_QUIET;tick++)assert(st_ach_live_notice_step(&notice,&notice_view,1u)==ST_ACH_NOTICE_NONE);
     assert(st_ach_live_save(&game,&scores));
     notice_wait(&notice,&notice_view);assert(notice.toast.count==1u && notice.toast.ids[0]==ST_ACH_OPEN_BUSINESS);
     for(tick=0u;tick<ST_ACH_UI_TOAST_FRAMES-1u;tick++)assert(st_ach_live_notice_step(&notice,&notice_view,1u)==ST_ACH_NOTICE_NONE);
     assert(st_ach_live_notice_step(&notice,&notice_view,0u)==ST_ACH_NOTICE_RESTORE);
     st_ach_live_view(&view,&game);assert(view.acknowledged[0]==1u);
     notice_wait(&notice,&notice_view);
     select_player(1u);
     assert(st_ach_live_notice_step(&notice,&notice_view,1u)==ST_ACH_NOTICE_RESTORE);
     select_player(0u);notice_wait(&notice,&notice_view);notice_finish(&notice,&notice_view);
     st_ach_live_view(&view,&game);assert(view.acknowledged[0]==5u);
     /* Completion is in RAM until the normal dirty-save checkpoint. */
     st_ach_live_view(&view,0);assert(view.acknowledged[0]==1u);
     assert(st_ach_live_save(&game,&scores));
     assert(st_ach_live_load(&loaded)==ST_RESTORE_OK && !memcmp(&game,&loaded,sizeof(game)));
     st_ach_live_view(&view,&loaded);assert(view.earned[0]==5u && view.acknowledged[0]==5u);
     for(tick=0u;tick<2u*ST_ACH_NOTICE_QUIET;tick++)assert(st_ach_live_notice_step(&notice,&notice_view,1u)==ST_ACH_NOTICE_NONE);
     select_player(1u);st_ach_live_view(&view,0);assert(!view.earned[0]);
     assert(!st_ach_live_save(&game,&scores));
     select_player(0u);assert(st_ach_live_load(&loaded)==ST_RESTORE_OK);
     assert(st_game_new(&game,95601u,0u));st_ach_live_start(&game);
     assert(st_ach_live_save(&game,&scores));
     st_ach_live_view(&view,&game);assert(view.earned[0]==5u && view.active);
     assert(st_sram_read_achievements(&state) && !st_ach_has(state.career,ST_ACH_OPEN_BUSINESS));
    }
    puts("PASS: real selected-player SRAM adapter; four profiles, CRC-valid semantic fallback, torn commits, rejection and restore");
    puts("PASS: actual review runtime training, real trade, durable title view, live view and career replacement");
    puts("PASS: live notice waits for committed awards, cancel/profile guard, timed acknowledgment, durable reload");
    test_live_actions();test_meltdown_awards();test_live_legacy();test_courier();test_live_ng();test_smuggler();test_ng_names();test_port_only_exports();test_live_scenarios();test_explore_chart();test_explore_completion();test_rare_rewards();test_lifetime_replacement();test_frontier_profile();
    return 0;
}
