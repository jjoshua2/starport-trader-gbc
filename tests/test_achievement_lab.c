/* Unit tests and actual command evidence for host prototype. */
#include "achievement_lab.h"
#include "career.h"
#include "campaign.h"
#include "boss_quests.h"
#include "cargo_quests.h"
#include "experiment.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g,before;
static STAchievementState players[4];
static STHighScores scores;
/* Genuine escape action, including automatic port repair after the round. */
static void test_close_call(void){
    static const uint8_t hulls[]={10u,15u,16u,10u};
    unsigned i;
    for(i=0u;i<sizeof(hulls);i++){
        STAchievementState s={0};STEncounterEvidence ev;
        STEncounterSession *session;
        assert(st_game_new(&g,93220u,0u));
        g.credits=50000u;g.preferences|=ST_PREF_AUTO_REPAIR;g.hull=hulls[i];
        g.encounter.active=1u;g.encounter.arrival_pending=1u;g.encounter.kind=ST_ENC_PIRATE;
        session=&g.encounter.session;session->difficulty=0u;session->phase=ST_ENC_ACTIVE;
        session->hostile=(uint8_t)(i<3u);session->opponent.kind=ST_ENC_PIRATE;
        session->opponent.ship.ship_type=ST_SHIP_GNAT;
        session->opponent.ship.hull=100u;session->player.hull=g.hull;
        session->player.max_hull=st_game_hull_max(&g);
        memset(session->opponent.ship.weapon,-1,sizeof(session->opponent.ship.weapon));
        before=g;
        assert(st_game_encounter_action_evidence(&g,ST_ENC_ACTION_FLEE,&ev)==ST_ENC_OUTCOME_ESCAPED);
        assert(ev.escape_hull==hulls[i] && ev.escape_max_hull==100u && ev.hostile_escape==(i<3u));
        assert(g.hull==st_game_hull_max(&g));
        st_ach_encounter(&s,&before,ST_ENC_OUTCOME_ESCAPED,&ev);
        assert(st_ach_has(s.profile,ST_ACH_CLOSE_CALL)==(i<2u));
        assert(st_game_encounter_action(&before,ST_ENC_ACTION_FLEE)==ST_ENC_OUTCOME_ESCAPED);
        assert(!memcmp(&g,&before,sizeof(g)));
        assert(st_game_encounter_action_evidence(&g,ST_ENC_ACTION_FLEE,&ev)==ST_ENC_OUTCOME_INVALID);
        assert(!ev.escape_hull && !ev.escape_max_hull && !ev.hostile_escape && !ev.opponent_destroyed);
    }
}
/* Synthetic threshold fixtures are not frequency samples. All positive
 * cases use the real ending API, and a purchase alone cannot qualify. */
static void test_moonshot(void){
    unsigned i;
    static const struct {uint16_t days;uint8_t mode,mask,difficulty,expected;} cases[]={
        {199u,0u,0u,0u,1u},{200u,0u,0u,2u,1u},{201u,0u,0u,2u,0u},
        {200u,1u,4u,3u,1u},{200u,2u,1u,3u,1u},{200u,3u,0u,4u,1u},
        {200u,4u,0u,3u,0u}
    };
    for(i=0u;i<sizeof(cases)/sizeof(cases[0]);i++){
        STAchievementState s={0};
        STAchievementStory story;
        assert(st_game_new(&g,93010u+i,cases[i].difficulty));
        assert(st_career_copy_name(g.commander_name,"MOONSHOT TEST"));
        assert(st_ach_mode(&s,cases[i].mode,cases[i].mask,cases[i].difficulty));
        g.days=cases[i].days;g.campaign.moon_bought=1u;g.current=ST_EVENT_UTOPIA;
        st_ach_observe(&s,&g);assert(!st_ach_has(s.profile,ST_ACH_QUICK_MOON));
        st_scores_clear(&scores);assert(st_career_finish(&g,&scores,ST_CAREER_CHARTERED));
        st_ach_observe(&s,&g);
        assert(st_ach_has(s.profile,ST_ACH_QUICK_MOON)==cases[i].expected);
        assert(st_ach_has(s.career,ST_ACH_QUICK_MOON)==cases[i].expected);
        assert(st_ach_has(s.new_this_career,ST_ACH_QUICK_MOON)==cases[i].expected);
        st_ach_story(&s,&g,&story);
        assert(st_ach_has(story.facts,ST_ACH_QUICK_MOON)==cases[i].expected);
        assert(st_ach_state_valid(&s));
        st_ach_observe(&s,&g); /* idempotent observation of the same result */
        assert(st_ach_has(s.profile,ST_ACH_QUICK_MOON)==cases[i].expected);
        st_ach_begin(&s);
        assert(st_ach_has(s.profile,ST_ACH_QUICK_MOON)==cases[i].expected);
        assert(!st_ach_has(s.career,ST_ACH_QUICK_MOON) && !st_ach_has(s.new_this_career,ST_ACH_QUICK_MOON));
    }
    for(i=0u;i<2u;i++){
        STAchievementState s={0};
        assert(st_game_new(&g,93030u+i,2u));
        g.days=200u;g.campaign.moon_bought=1u;g.current=ST_EVENT_UTOPIA;
        if(i){g.hull=0u;g.game_over=ST_CAREER_PENDING_DEFEAT;}
        st_scores_clear(&scores);
        assert(st_career_finish(&g,&scores,i?ST_CAREER_DEFEAT:ST_CAREER_RETIRED));
        st_ach_observe(&s,&g);assert(!st_ach_has(s.profile,ST_ACH_QUICK_MOON));
    }
}
/* Synthetic voyage-state boundaries with genuine port sale commands. */
static void test_silent_cargo(void){
    unsigned i;
    for(i=0u;i<2u;i++){
        STAchievementState s={0},saved;
        STAchievementStory story;
        uint8_t wire[ST_ACH_STATE_BYTES],good=i?ST_GOOD_CRYSTALS:ST_GOOD_BLASTERS;
        uint8_t bit=(uint8_t)(1u<<i);
        assert(st_game_new(&g,93040u+i,2u));
        assert(st_career_copy_name(g.commander_name,"CARGO TEST"));
        g.cargo[good]=2u;g.cost_basis[good]=100u;g.sell_price[good]=70u;
        before=g;assert(st_game_sell(&g,good,1u)==ST_TRADE_OK);
        st_ach_sale(&s,&before,&g,good);
        assert(!st_ach_has(s.profile,ST_ACH_SMUGGLER)); /* same-port profit */
        g=before;g.current=(uint8_t)((g.current+1u)%ST_SYSTEMS);g.encounter.arrival_pending=1u;
        st_ach_cargo_transition(&s,&before,&g,1u,ST_GOODS);
        assert(s.cargo_proof==bit && !st_ach_has(s.profile,ST_ACH_SMUGGLER));
        st_ach_encode(wire,&s);assert(st_ach_decode(&saved,wire) && st_ach_equal(&s,&saved));
        before=g;assert(st_game_sell(&g,good,1u)==ST_TRADE_OK);
        st_ach_sale(&s,&before,&g,good);assert(!st_ach_has(s.profile,ST_ACH_SMUGGLER));
        assert(!s.margin_hi && s.margin_lo==20u); /* no margin from in-flight sale */
        g=before;g.encounter.arrival_pending=0u;
        before=g;g.cargo[good]++;g.cost_basis[good]+=50u;
        st_ach_cargo_transition(&s,&before,&g,0u,ST_GOODS);assert(!s.cargo_proof);
        g=before;s=saved; /* alternate intact arrival */
        st_ach_encounter(&s,&g,ST_ENC_OUTCOME_RESCUED,0);assert(!s.cargo_proof);
        s=saved;st_ach_encounter(&s,&g,ST_ENC_OUTCOME_SEIZED,0);assert(!s.cargo_proof);
        s=saved;g.sell_price[good]=40u;before=g;
        assert(st_game_sell(&g,good,1u)==ST_TRADE_OK);st_ach_sale(&s,&before,&g,good);
        st_ach_cargo_transition(&s,&before,&g,0u,good);
        assert(s.cargo_proof==bit && !st_ach_has(s.profile,ST_ACH_SMUGGLER));
        g.sell_price[good]=70u;before=g;assert(st_game_sell(&g,good,1u)==ST_TRADE_OK);
        st_ach_sale(&s,&before,&g,good);st_ach_cargo_transition(&s,&before,&g,0u,good);
        assert(!s.cargo_proof && st_ach_has(s.profile,ST_ACH_SMUGGLER));
        assert(st_ach_has(s.career,ST_ACH_SMUGGLER) && st_ach_has(s.new_this_career,ST_ACH_SMUGGLER));
        g.game_over=ST_CAREER_DEFEAT;st_ach_story(&s,&g,&story);
        assert(st_ach_has(story.facts,ST_ACH_SMUGGLER));
        st_ach_begin(&s);assert(!s.cargo_proof && !st_ach_has(s.career,ST_ACH_SMUGGLER));
        assert(st_ach_has(s.profile,ST_ACH_SMUGGLER));
    }
}
/* Real combat round with both hulls critically damaged and a rescue.
 * Palm's displayed kill counter does not count mutual destruction. */
static void test_mutual_destruction(void){
    unsigned seed;
    for(seed=93210u;seed<93338u;seed++){
        STAchievementState s={0};STEncounterEvidence ev;
        STEncounterSession *session;
        assert(st_game_new(&g,seed,4u));
        assert(st_ach_capture_start(&s,&g,20u));
        g.credits=2000u;g.hull=1u;g.services.escape_pod=1u;
        g.encounter.active=g.encounter.arrival_pending=1u;g.encounter.kind=ST_ENC_PIRATE;
        session=&g.encounter.session;session->difficulty=4u;session->phase=ST_ENC_ACTIVE;
        session->hostile=1u;session->opponent.kind=ST_ENC_PIRATE;
        session->player.hull=session->opponent.ship.hull=1u;
        session->player.max_hull=session->opponent.ship.max_hull=100u;
        session->player.fighter=session->opponent.ship.fighter=10u;
        session->player.ship_type=session->opponent.ship.ship_type=ST_SHIP_GNAT;
        memset(session->player.weapon,-1,sizeof(session->player.weapon));
        memset(session->opponent.ship.weapon,-1,sizeof(session->opponent.ship.weapon));
        memset(session->player.shield,-1,sizeof(session->player.shield));
        memset(session->opponent.ship.shield,-1,sizeof(session->opponent.ship.shield));
        session->player.weapon[0]=session->opponent.ship.weapon[0]=2;
        before=g;
        if(st_game_encounter_action_evidence(&g,ST_ENC_ACTION_ATTACK,&ev)!=ST_ENC_OUTCOME_RESCUED || !ev.opponent_destroyed)continue;
        assert(!g.kills && g.hull && !g.game_over);
        st_ach_encounter(&s,&before,ST_ENC_OUTCOME_RESCUED,&ev);
        assert(s.opponent_destroyed && st_ach_has(s.profile,ST_ACH_SECOND_CHANCE));
        g.campaign.moon_bought=1u;g.current=ST_EVENT_UTOPIA;
        st_scores_clear(&scores);assert(st_career_finish(&g,&scores,ST_CAREER_CHARTERED));
        st_ach_observe(&s,&g);
        assert(!st_ach_has(s.profile,ST_ACH_PEACEFUL) && st_ach_has(s.profile,ST_ACH_PURIST));
        break;
    }
    assert(seed<93338u);
}
/* Ending fixtures use the actual ending API. The 21/25-point starting
 * snapshots are synthetic here; the full challenge runner creates genuine
 * higher-budget careers and independently verifies the award predicates. */
static void test_victory_styles(void){
    static const struct {uint8_t difficulty,mode,mask,budget,kill,peace,purist;} cases[]={
        {0,0,0,20,0,1,0},{4,0,0,20,0,1,1},{4,0,0,20,1,0,1},
        {4,0,0,20,2,0,1},{4,0,0,21,0,1,0},{4,0,0,25,0,1,0},
        {4,1,1,20,0,1,0},{4,3,0,20,0,1,0},{4,4,0,20,0,0,0},{4,0,0,0,0,0,0}
    };
    unsigned i;
    for(i=0u;i<sizeof(cases)/sizeof(cases[0]);i++){
        STAchievementState s={0},decoded;STAchievementStory story;
        uint8_t wire[ST_ACH_STATE_BYTES];
        assert(st_game_new(&g,93340u+i,cases[i].difficulty));
        assert(st_ach_mode(&s,cases[i].mode,cases[i].mask,cases[i].difficulty));
        if(cases[i].budget){
            g.commander_fighter=(uint8_t)(5u+cases[i].budget-20u);
            assert(!st_ach_capture_start(&s,&g,19u));
            assert(st_ach_capture_start(&s,&g,cases[i].budget));
            assert(!st_ach_capture_start(&s,&g,cases[i].budget));
            assert(!st_ach_mode(&s,0u,0u,0u));
            /* Training or old tonic can change the sum after creation. */
            g.commander_fighter=cases[i].budget==20u?6u:5u;
        }
        if(cases[i].kill==1u)g.kills=1u;
        if(cases[i].kill==2u)st_ach_encounter(&s,&g,ST_ENC_OUTCOME_WON,0); /* uncounted rare-ship victory */
        g.days=250u;g.campaign.moon_bought=1u;g.current=ST_EVENT_UTOPIA;
        st_ach_observe(&s,&g);
        assert(!st_ach_has(s.profile,ST_ACH_PEACEFUL) && !st_ach_has(s.profile,ST_ACH_PURIST));
        st_ach_encode(wire,&s);assert(st_ach_decode(&decoded,wire) && st_ach_equal(&s,&decoded));s=decoded;
        st_scores_clear(&scores);assert(st_career_finish(&g,&scores,ST_CAREER_CHARTERED));
        st_ach_observe(&s,&g);
        assert(st_ach_has(s.career,ST_ACH_PEACEFUL)==cases[i].peace);
        assert(st_ach_has(s.career,ST_ACH_PURIST)==cases[i].purist);
        st_ach_story(&s,&g,&story);assert(st_ach_has(story.facts,ST_ACH_PEACEFUL)==cases[i].peace);
        assert(st_ach_has(story.facts,ST_ACH_PURIST)==cases[i].purist);
        st_ach_begin(&s);assert(!s.starting_budget && !s.opponent_destroyed);
        assert(st_ach_has(s.profile,ST_ACH_PEACEFUL)==cases[i].peace);
        assert(st_ach_has(s.profile,ST_ACH_PURIST)==cases[i].purist);
    }
    for(i=0u;i<2u;i++){
        STAchievementState s={0};assert(st_game_new(&g,93400u+i,4u));
        assert(st_ach_capture_start(&s,&g,20u));
        if(i){g.hull=0u;g.game_over=ST_CAREER_PENDING_DEFEAT;}
        st_scores_clear(&scores);assert(st_career_finish(&g,&scores,i?ST_CAREER_DEFEAT:ST_CAREER_RETIRED));
        st_ach_observe(&s,&g);assert(!st_ach_has(s.profile,ST_ACH_PEACEFUL) && !st_ach_has(s.profile,ST_ACH_PURIST));
    }
}
/* Lottery is a deterministic starting-port event, not a wager. Exercise
 * the actual new-game and accepted-quest paths across all difficulties. */
static void test_lucky_day(void){
    unsigned seed,d;
    for(seed=93410u;seed<93474u;seed++)for(d=0u;d<ST_DIFFICULTIES;d++){
        STAchievementState s={0};uint32_t cash;
        assert(st_game_new(&g,seed,(uint8_t)d));
        st_ach_observe(&s,&g);assert(!st_ach_has(s.profile,ST_ACH_LOTTERY));
        if(d<2u){
            assert(g.lottery_location==g.current && st_campaign_event(&g)==ST_EVENT_LOTTERY);
            cash=g.credits;assert(st_campaign_accept(&g)==ST_TRADE_OK && g.credits==cash+ST_EVENT_LOTTERY_REWARD);
            st_ach_quest(&s,ST_EVENT_LOTTERY);assert(st_ach_has(s.profile,ST_ACH_LOTTERY));
            assert(st_campaign_event(&g)!=ST_EVENT_LOTTERY);
        }else assert(g.lottery_location==ST_EVENT_NO_LOCATION && st_campaign_event(&g)!=ST_EVENT_LOTTERY);
    }
}
void test_flight_school(void);
/* Synthetic aggregate fixtures: leave each possible prerequisite missing. */
static void test_completionist(void){
    unsigned missing,i,goal;
    for(missing=0u;missing<ST_ACH_COUNT;missing++){
        STAchievementState s={0},bad;
        uint8_t wire[ST_ACH_STATE_BYTES];
        if(missing==ST_ACH_COMPLETIONIST)continue;
        for(i=0u;i<ST_ACH_COUNT;i++)if(i!=missing && i!=ST_ACH_COMPLETIONIST)
            s.profile[i>>3]|=(uint8_t)(1u<<(i&7u));
        assert(st_ach_completion_progress(&s,&goal)==62u && goal==63u);
        assert(st_ach_state_valid(&s) && !st_ach_record(&s,ST_ACH_COMPLETIONIST));
        bad=s;bad.profile[ST_ACH_COMPLETIONIST>>3]|=1u<<(ST_ACH_COMPLETIONIST&7u);
        assert(!st_ach_state_valid(&bad));
        st_ach_encode(wire,&bad);assert(!st_ach_decode(&bad,wire));
        if(missing==ST_ACH_FLIGHT_SCHOOL)st_ach_training_complete(&s);
        else if(missing==ST_ACH_LEGEND)st_ach_sync_progress(&s,5u);
        else if(missing==ST_ACH_FLEET){for(i=0u;i<ST_BUYABLE_SHIPS;i++)st_ach_ship(&s,(uint8_t)i);}
        else if(missing==ST_ACH_ALL_MODIFIERS || missing==ST_ACH_ALL_DIFFICULTIES){
            assert(st_game_new(&g,93100u,3u));
            if(missing==ST_ACH_ALL_MODIFIERS)assert(st_ach_mode(&s,1u,1u,3u));
            g.campaign.moon_bought=1u;g.current=ST_EVENT_UTOPIA;
            st_scores_clear(&scores);assert(st_career_finish(&g,&scores,ST_CAREER_CHARTERED));
            st_ach_observe(&s,&g);
        }else assert(st_ach_record(&s,missing));
        assert(st_ach_has(s.profile,ST_ACH_COMPLETIONIST) && st_ach_has(s.new_this_career,ST_ACH_COMPLETIONIST));
        assert(!st_ach_has(s.career,ST_ACH_COMPLETIONIST) && st_ach_state_valid(&s));
        st_ach_encode(wire,&s);assert(st_ach_decode(&bad,wire) && st_ach_equal(&s,&bad));
        st_ach_begin(&s);st_ach_training_complete(&s);
        assert(st_ach_has(s.profile,ST_ACH_COMPLETIONIST) && !st_ach_has(s.new_this_career,ST_ACH_COMPLETIONIST));
    }
}
/* Native oracle: exact signed two-word accumulation with carry, borrow,
 * cancellation and both saturation limits. No signed-overflow UB. */
static void test_margin_words(void){
    STAchievementState s={0};int64_t oracle=0;uint32_t rng=1234567u;
    unsigned i;
    assert(sizeof(STAchAction)<=36u);
    for(i=0u;i<20000u;i++){
        uint32_t proceeds,cost;int64_t delta;uint16_t expected;
        rng=rng*1664525u+1013904223u;proceeds=rng;
        rng=rng*1664525u+1013904223u;cost=rng;
        if(i%97u==0u)oracle=i&1u?INT64_MAX-123:INT64_MIN+123;
        s.margin_lo=(uint32_t)(uint64_t)oracle;s.margin_hi=(uint32_t)((uint64_t)oracle>>32);
        delta=(int64_t)proceeds-cost;
        if(delta>0 && oracle>INT64_MAX-delta)oracle=INT64_MAX;
        else if(delta<0 && oracle<INT64_MIN-delta)oracle=INT64_MIN;
        else oracle+=delta;
        st_ach_margin_add(&s,proceeds,cost);
        assert(s.margin_lo==(uint32_t)(uint64_t)oracle && s.margin_hi==(uint32_t)((uint64_t)oracle>>32));
        expected=oracle<=0?0u:oracle>=10000?10000u:(uint16_t)oracle;
        assert(st_ach_margin_progress(&s)==expected);
    }
}
static void test_compact_commands(void){
    STAchievementState s={0},prior;STAchAction a;
    unsigned good;
    assert(st_game_new(&g,93490u,0u));assert(st_ach_capture_start(&s,&g,20u));
    prior=s;st_ach_action_capture(&a,&g,ST_ACH_ACT_SELL,ST_GOODS);
    assert(st_game_sell(&g,ST_GOODS,1u)!=ST_TRADE_OK);
    st_ach_action_commit(&s,&a,&g,0u,0u,0);assert(st_ach_equal(&s,&prior));
    for(good=0u;good<ST_GOODS;good++){
        st_ach_action_capture(&a,&g,ST_ACH_ACT_BUY,(uint8_t)good);
        if(st_game_buy(&g,(uint8_t)good,1u)==ST_TRADE_OK)break;
    }
    assert(good<ST_GOODS);st_ach_action_commit(&s,&a,&g,1u,0u,0);
    assert(st_ach_has(s.profile,ST_ACH_OPEN_BUSINESS));
    st_ach_action_capture(&a,&g,ST_ACH_ACT_SELL,(uint8_t)good);
    assert(st_game_sell(&g,(uint8_t)good,1u)==ST_TRADE_OK);
    st_ach_action_commit(&s,&a,&g,1u,0u,0);
    assert(st_ach_state_valid(&s));
}
int main(void){
    unsigned i,j;
    STAchievementState *s=&players[0];
    STAchievementStory story;
    for(i=0;i<ST_ACH_COUNT;i++){
        assert(st_ach_catalog[i].title && strlen(st_ach_catalog[i].title)<=20u);
        for(j=0;j<i;j++)assert(strcmp(st_ach_catalog[i].title,st_ach_catalog[j].title));
        assert(st_ach_catalog[i].requirement && *st_ach_catalog[i].requirement);
    }
    assert(!st_ach_record(s,ST_ACH_FLIGHT_SCHOOL));
    assert(!st_ach_record(s,128u));
    assert(!st_ach_record(s,ST_ACH_ALL_DIFFICULTIES));
    assert(!st_ach_record(s,ST_ACH_LEGEND));
    assert(ST_ACH_COUNT==64u && ST_ACH_MASK_BYTES==8u);
    assert(!strcmp(st_ach_title(s->profile,ST_ACH_GOOD_TONIC),"???"));
    assert(!strcmp(st_ach_requirement(s->profile,ST_ACH_GOOD_TONIC),"Hidden achievement"));
    assert(!strcmp(st_ach_title(s->profile,ST_ACH_FLIGHT_SCHOOL),"Flight School"));
    assert(!st_ach_record(s,ST_ACH_COMPLETIONIST));
    assert(!st_ach_title(s->profile,ST_ACH_COUNT));
    assert(st_game_new(&g,93000u,2u));
    assert(st_career_copy_name(g.commander_name,"MIRA VOSS"));
    before=g;st_ach_observe(s,&g);assert(!memcmp(&g,&before,sizeof(g)));
    assert(!st_ach_has(s->profile,ST_ACH_FIRST_FLIGHT));
    assert(!st_ach_has(s->profile,ST_ACH_WELL_EQUIPPED));
    assert(st_game_borrow(&g,100u)==100u);
    assert(st_game_repay(&g,50u)==50u && g.debt==50u);
    assert(!st_ach_has(s->profile,ST_ACH_DEBT_FREE));
    assert(st_game_repay(&g,50u)==50u && !g.debt);
    assert(st_ach_record(s,ST_ACH_DEBT_FREE));
    assert(!st_ach_record(s,ST_ACH_DEBT_FREE));
    for(i=0;i<ST_GOODS;i++)if(st_game_buy(&g,(uint8_t)i,1u)==ST_TRADE_OK)break;
    assert(i<ST_GOODS);assert(st_ach_record(s,ST_ACH_OPEN_BUSINESS));
    before=g;assert(st_game_sell(&g,(uint8_t)i,1u)==ST_TRADE_OK);
    st_ach_sale(s,&before,&g,(uint8_t)i);
    assert(!st_ach_has(s->profile,ST_ACH_PROFIT));
    assert(!st_ach_has(players[1].profile,ST_ACH_DEBT_FREE));
    /* Synthetic threshold fixtures are not simulated playthroughs. */
    for(i=0;i<ST_SYSTEMS;i++)st_game_mark_visited(&g,(uint8_t)i);
    g.encounter.arrival_pending=1u;st_ach_observe(s,&g);
    assert(!st_ach_has(s->profile,ST_ACH_CARTOGRAPHER));
    g.encounter.arrival_pending=0u;st_ach_observe(s,&g);
    assert(st_ach_has(s->profile,ST_ACH_CARTOGRAPHER));
    g.police_score=-71;st_ach_observe(s,&g);
    g.police_score=-5;st_ach_observe(s,&g);
    assert(st_ach_has(s->profile,ST_ACH_REFORMED));
    g.campaign_extra.invasion=ST_INVASION_FAILED;
    g.cargo_quests.reactor=ST_REACTOR_MELTDOWN;
    g.experiment_status=ST_EX_FAILED;st_ach_observe(s,&g);
    assert(!st_ach_has(s->profile,ST_ACH_GEMULON));
    assert(!st_ach_has(s->profile,ST_ACH_REACTOR));
    assert(!st_ach_has(s->profile,ST_ACH_EXPERIMENT));
    g.campaign.moon_bought=1u;st_ach_observe(s,&g);
    assert(!st_ach_has(s->profile,ST_ACH_FIRST_MOON));
    st_ach_story(s,&g,&story);assert(!story.name[0]);
    g.game_over=ST_CAREER_RETIRED;st_ach_story(s,&g,&story);assert(!story.name[0]);
    g.game_over=ST_CAREER_DEFEAT;st_ach_story(s,&g,&story);
    assert(!strcmp(story.name,"MIRA VOSS"));
    assert(st_ach_has(story.facts,ST_ACH_CARTOGRAPHER));
    assert(st_ach_has(story.new_facts,ST_ACH_CARTOGRAPHER));
    assert(!st_ach_has(story.facts,ST_ACH_DEBT_FREE));
    assert(!st_ach_has(story.facts,ST_ACH_FIRST_MOON));
    st_ach_begin(s);assert(!st_ach_has(s->career,ST_ACH_CARTOGRAPHER));
    assert(st_ach_has(s->profile,ST_ACH_CARTOGRAPHER));
    assert(!st_ach_record(s,ST_ACH_CARTOGRAPHER));
    assert(st_ach_has(s->career,ST_ACH_CARTOGRAPHER));
    assert(!st_ach_has(s->new_this_career,ST_ACH_CARTOGRAPHER));
    st_ach_encounter(s,&g,ST_ENC_OUTCOME_TONIC_GOOD,0);
    assert(!strcmp(st_ach_title(s->profile,ST_ACH_GOOD_TONIC),"Bottled Fortune"));
    for(i=0;i<5;i++){
        st_ach_begin(s);assert(st_game_new(&g,93001u,(uint8_t)i));
        assert(st_career_copy_name(g.commander_name,"ORION VALE"));
        g.campaign.moon_bought=1u;g.current=ST_EVENT_UTOPIA;
        st_scores_clear(&scores);
        assert(st_career_finish(&g,&scores,ST_CAREER_CHARTERED));
        st_ach_observe(s,&g);
        assert(st_ach_has(s->profile,ST_ACH_MOON_BEGINNER+i));
        assert(st_ach_has(s->profile,ST_ACH_ALL_DIFFICULTIES)==(i==4));
        st_ach_story(s,&g,&story);
        assert(!strcmp(story.name,"ORION VALE"));
        assert(!st_ach_has(story.facts,ST_ACH_CARTOGRAPHER));
        assert(!st_ach_has(story.facts,ST_ACH_ALL_DIFFICULTIES));
    }
    before=g;st_ach_observe(s,&g);assert(!memcmp(&g,&before,sizeof(g)));
    for(i=1;i<4;i++)assert(!st_ach_has(players[i].profile,ST_ACH_FIRST_MOON));
    s=&players[1];
    for(i=0u;i<3u;i++){
        STAchievementState candidate;
        uint8_t offer=st_ach_discovery_offer(s,1u,93005u);
        assert(offer && !(s->discovered_core&offer));
        assert(!st_ach_discovery_offer(s,0u,93005u));
        assert(!st_ach_prepare_career(s,&candidate,0u,2u,offer,3u,20u,93005u));
        assert(st_ach_prepare_career(s,&candidate,1u,2u,offer,3u,21u,93005u));
        assert(!(s->discovered_core&offer)); /* cancel leaves original intact */
        *s=candidate; /* simulate committing the fresh career */
        assert(s->discovered_core&offer);
        assert(st_ach_available_scenarios(s,1u)&offer);
        assert(!st_ach_has(s->profile,ST_ACH_HARD_PLUS));
        assert(st_game_new(&g,93005u,3u));
        g.game_over=ST_CAREER_DEFEAT;st_ach_observe(s,&g);
        assert(!st_ach_has(s->profile,ST_ACH_HARD_PLUS));
    }
    assert(s->discovered_core==7u);
    {STAchievementState candidate;unsigned seed;uint8_t seen=0u,offer=st_ach_discovery_offer(s,1u,93005u);
     for(seed=0u;seed<100u;seed++)seen|=st_ach_discovery_offer(s,1u,seed);
     assert(seen==7u && offer && !st_ach_discovery_offer(s,0u,93005u));
     assert(!st_ach_prepare_career(s,&candidate,1u,2u,0u,3u,21u,93005u));
     assert(!st_ach_prepare_career(s,&candidate,1u,2u,offer==1u?2u:1u,3u,21u,93005u));
     assert(st_ach_prepare_career(s,&candidate,1u,2u,offer,3u,21u,93005u));
     assert(st_game_new(&g,93005u,3u));g.campaign.moon_bought=1u;g.current=ST_EVENT_UTOPIA;
     st_scores_clear(&scores);assert(st_career_finish(&g,&scores,ST_CAREER_CHARTERED));
     st_ach_observe(&candidate,&g);assert(st_ach_has(candidate.profile,ST_ACH_HARD_PLUS));
     assert(!st_ach_has(s->profile,ST_ACH_HARD_PLUS));
    }
    for(i=0u;i<3u;i++){
        STAchievementState candidate;
        assert(st_ach_prepare_career(s,&candidate,1u,1u,(uint8_t)(1u<<i),1u,21u,0u));
        *s=candidate;
        assert(st_game_new(&g,93005u,1u));
        g.campaign.moon_bought=1u;g.current=ST_EVENT_UTOPIA;
        st_scores_clear(&scores);assert(st_career_finish(&g,&scores,ST_CAREER_CHARTERED));
        st_ach_observe(s,&g);assert(st_ach_has(s->career,ST_ACH_WARZONE+i));
        assert(s->scenario_best[i]==2u && !st_ach_has(s->career,ST_ACH_MOON_EASY));
        assert(st_ach_has(s->profile,ST_ACH_ALL_MODIFIERS)==(i==2u));
        assert(st_ach_state_valid(s));
    }
    {STAchievementState candidate;
     assert(!st_ach_prepare_career(s,&candidate,0u,0u,0u,4u,20u,0u));
     assert(st_ach_prepare_career(s,&candidate,1u,0u,0u,4u,20u,0u));
     assert(!st_ach_prepare_career(s,&candidate,1u,3u,0u,4u,21u,0u));
     assert(st_ach_prepare_career(s,&candidate,2u,3u,0u,4u,22u,0u));
     assert(!st_ach_prepare_career(s,&candidate,2u,3u,0u,4u,25u,0u));
     assert(st_ach_prepare_career(s,&candidate,5u,3u,0u,4u,25u,0u));
     assert(!st_ach_prepare_career(s,&candidate,1u,1u,8u,0u,21u,0u));
     st_ach_record(s,ST_ACH_WORMHOLE);
     assert(!(st_ach_available_scenarios(s,1u)&ST_ACH_BONUS_NETWORK));
     assert(!st_ach_prepare_career(s,&candidate,1u,1u,8u,0u,21u,0u));
     assert(st_game_new(&g,93009u,2u));
     g.experiment_status=ST_EX_FAILED;st_ach_observe(s,&g);
     assert(!(st_ach_available_scenarios(s,1u)&ST_ACH_BONUS_NETWORK));
     g.experiment_status=ST_EX_READY;st_ach_observe(s,&g);
     assert(st_ach_has(s->profile,ST_ACH_EXPERIMENT));
     assert(!st_ach_available_scenarios(s,0u));
     assert(st_ach_prepare_career(s,&candidate,1u,1u,8u,0u,21u,0u));
     assert(!st_ach_prepare_career(s,&candidate,1u,2u,8u,3u,21u,0u));
     assert(st_ach_prepare_career(s,&candidate,2u,3u,0u,4u,22u,0u));
     *s=candidate;
    }
    assert(st_game_new(&g,93006u,4u));
    g.campaign.moon_bought=1u;g.current=ST_EVENT_UTOPIA;
    st_scores_clear(&scores);assert(st_career_finish(&g,&scores,ST_CAREER_CHARTERED));
    st_ach_observe(s,&g);assert(st_ach_has(s->career,ST_ACH_IMPOSSIBLE_PLUS));
    assert(!st_ach_has(s->career,ST_ACH_MOON_IMPOSSIBLE));
    assert(!st_ach_has(s->career,ST_ACH_TRADE_EMBARGO));
    assert(st_ach_state_valid(s));
    /* Aggregate progress is not a per-captain or named story feat. */
    s=&players[3];
    for(i=0u;i<5u;i++){st_ach_sync_progress(s,(uint16_t)i);assert(!st_ach_has(s->profile,ST_ACH_LEGEND));}
    st_ach_sync_progress(s,5u);
    assert(st_ach_has(s->profile,ST_ACH_LEGEND) && st_ach_has(s->new_this_career,ST_ACH_LEGEND));
    assert(!st_ach_has(s->career,ST_ACH_LEGEND) && st_ach_state_valid(s));
    st_ach_begin(s);st_ach_sync_progress(s,UINT16_MAX);
    assert(st_ach_has(s->profile,ST_ACH_LEGEND) && !st_ach_has(s->new_this_career,ST_ACH_LEGEND));
    assert(!st_ach_has(players[0].profile,ST_ACH_LEGEND));
    test_margin_words();test_compact_commands();test_close_call();test_moonshot();test_silent_cargo();test_flight_school();test_completionist();test_victory_styles();test_mutual_destruction();test_lucky_day();
    printf("PASS: %u achievement definitions, %u implemented in host lab; profile isolation, named story facts and victory gates\n",ST_ACH_COUNT,ST_ACH_COUNT);
    return 0;
}
