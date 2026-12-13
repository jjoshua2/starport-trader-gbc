/* Original rare encounters: eligibility, exact gear exchanges, skill
 * limits, customs after actual looting, and persistent encounter state. */
#include "rare_encounters.h"
#include "campaign.h"
#include "crew.h"
#include "save_codec.h"
#include "news.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g,old,loaded;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static uint16_t roll(void *ctx,uint16_t n){return st_random(&((STGame*)ctx)->galaxy,n);}
static uint8_t sum(const STGame *x){return (uint8_t)(x->commander_pilot+x->commander_fighter+x->commander_trader+x->commander_engineer);}
static void fresh(uint8_t d){
    assert(st_game_new(&g,9876543UL,d));
    g.days=11u;g.credits=1000000UL;
    g.ship_type=9u;g.hull=200u;g.fuel=14u;
}
static void encounter(uint8_t kind){
    STEncounterShip player={0};
    STOpponentParams params={0};
    params.difficulty=g.difficulty;params.politics=g.galaxy.systems[g.current].market.politics;
    params.player_worth=10000u;params.police_record=g.police_score;
    player.ship_type=g.ship_type;player.ship_size=st_shiptypes[g.ship_type].size;
    player.hull=g.hull;player.max_hull=st_game_hull_max(&g);
    player.pilot=player.fighter=player.engineer=5u;
    memcpy(player.weapon,g.weapon,sizeof(g.weapon));memcpy(player.shield,g.shield,sizeof(g.shield));
    memcpy(player.shield_strength,g.shield_strength,sizeof(g.shield_strength));
    memset(&g.encounter,0,sizeof(g.encounter));
    assert(st_rare_start(&g,&player,&params,kind,roll) && st_rare_valid(&g));
}



static void test_visited_save(void){
    uint8_t a,b,c;
    fresh(2u);a=g.current;b=(uint8_t)((a+1u)%ST_SYSTEMS);c=(uint8_t)((a+2u)%ST_SYSTEMS);
    g.rare_seen=ST_RARE_OLD_SEEN;g.rare_news=1u;
    st_game_mark_visited(&g,b);g.galaxy.systems[b].countdown=1u;
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram) && st_game_visited(&loaded,a) && st_game_visited(&loaded,b) && !st_game_visited(&loaded,c));
    st_game_mark_visited(&g,c);st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram) && st_game_visited(&loaded,c));
    ram[ST_SAVE_FIELD_OFFSET(1u,visited)]^=1u;
    assert(st_save_load_slots(&loaded,ram) && !st_game_visited(&loaded,c));
}
static void test_active_tonic_save(void){
    uint8_t kind,index;
    for(index=0u;index<2u;index++)for(kind=ST_ENC_BOTTLE_OLD;kind<=ST_ENC_BOTTLE_GOOD;kind++){
        fresh(3u);encounter(kind);
        memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
        if(index)st_save_store_slots(ram,&g);
        assert(st_save_load_slots(&loaded,ram) && loaded.encounter.kind==kind);
        assert(loaded.encounter.session.opponent.kind==kind && loaded.rare_seen==g.rare_seen);
        assert(!loaded.marie_pending && !loaded.rare_news && st_rare_valid(&loaded));
        assert(st_game_encounter_action(&loaded,ST_ENC_ACTION_DRINK)==
            (kind==ST_ENC_BOTTLE_GOOD?ST_ENC_OUTCOME_TONIC_GOOD:ST_ENC_OUTCOME_TONIC_OLD));
        st_save_store_slots(ram,&loaded);
        assert(st_save_load_slots(&g,ram) && g.rare_seen==loaded.rare_seen);
        ram[ST_SAVE_FIELD_OFFSET(1u-index,marie_pending)]^=1u;
        assert(st_save_load_slots(&g,ram) && g.encounter.active && g.encounter.kind==kind);
    }
}
static void test_captains(void){
    uint8_t d,kind,actions[4],selected=0u,oldskill;
    for(d=0u;d<5u;d++)for(kind=ST_ENC_AHAB;kind<=ST_ENC_HUIE;kind++){
        fresh(d);
        /* A matching item is required, and a villain cannot meet them. */
        assert(!st_rare_eligible(&g,kind));
        g.shield[0]=1;g.shield_strength[0]=150u;
        g.shield[1]=2;g.shield_strength[1]=300u;
        g.weapon[0]=2;g.weapon[1]=1;
        st_game_set_police_score(&g,-10);
        assert(!st_rare_eligible(&g,kind));st_game_set_police_score(&g,-9);
        assert(st_rare_eligible(&g,kind));st_game_set_police_score(&g,0);
        {
            uint8_t level;
            for(level=8u;level<=10u;level++){
                STGame original=g;
                g.commander_pilot=g.commander_engineer=g.commander_trader=level;
                assert(st_rare_training_gain(&g,kind)==(level==10u?0u:level==8u && d<3u?2u:1u));
                if(level==10u)assert(!st_rare_eligible(&g,kind));
                else{
                    uint8_t gain=st_rare_training_gain(&g,kind);
                    oldskill=sum(&g);encounter(kind);
                    assert(st_game_encounter_needs_confirmation(&g,ST_ENC_ACTION_MEET));
                    assert(st_game_encounter_action(&g,ST_ENC_ACTION_MEET)==ST_ENC_OUTCOME_TRAINED);
                    assert(sum(&g)==oldskill+gain);
                }
                g=original;
            }
        }
        oldskill=sum(&g);encounter(kind);
        assert(g.encounter.session.opponent.ship.weapon[2]==2 && g.encounter.session.opponent.ship.shield[2]==1);
        assert(st_game_encounter_options(&g,actions,&selected)==3u && actions[1]==ST_ENC_ACTION_MEET);
        assert(!st_rare_eligible(&g,kind));
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_MEET)==ST_ENC_OUTCOME_TRAINED);
        assert(sum(&g)==oldskill+(d<3u?2u:1u));
        if(kind==ST_ENC_AHAB){
            assert(g.shield[0]==2 && g.shield_strength[0]==300u && g.shield[1]==-1 && !g.shield_strength[1]);
            assert(g.commander_pilot==5u+(d<3u?2u:1u));
        }else{
            assert(g.weapon[0]==1 && g.weapon[1]==-1);
            assert((kind==ST_ENC_CONRAD?g.commander_engineer:g.commander_trader)==5u+(d<3u?2u:1u));
        }
        memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
        assert(st_save_load_slots(&loaded,ram) && !st_rare_eligible(&loaded,kind));
    }
    fresh(2u);g.weapon[0]=2;encounter(ST_ENC_HUIE);
    g.encounter.session.opponent.ship.hull=1u;g.encounter.session.opponent.ship.engineer=1u;
    g.encounter.session.player.fighter=100u;
    memset(g.encounter.session.opponent.ship.weapon,-1,sizeof(g.encounter.session.opponent.ship.weapon));
    memset(g.encounter.session.opponent.ship.shield,-1,sizeof(g.encounter.session.opponent.ship.shield));
    memset(g.encounter.session.opponent.ship.shield_strength,0,sizeof(g.encounter.session.opponent.ship.shield_strength));
    for(d=0;d<100u && g.encounter.active;d++)(void)st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK);
    assert(!g.encounter.active && g.reputation>=300u && g.police_score<=-32 && (g.rare_news&32u));
}
static void test_tonic(void){
    uint8_t d,kind;
    for(d=0u;d<5u;d++)for(kind=ST_ENC_BOTTLE_OLD;kind<=ST_ENC_BOTTLE_GOOD;kind++){
        fresh(d);old=g;encounter(kind);
        assert(g.encounter.session.opponent.ship.ship_type==14u);
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_INVALID);
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_DRINK)==(kind==ST_ENC_BOTTLE_GOOD?ST_ENC_OUTCOME_TONIC_GOOD:ST_ENC_OUTCOME_TONIC_OLD));
        assert(sum(&g)==(kind==ST_ENC_BOTTLE_GOOD?(d<3u?22u:21u):(d<3u?20u:19u)));
        if(kind==ST_ENC_BOTTLE_OLD && d<3u)assert(g.commander_pilot!=old.commander_pilot ||
            g.commander_fighter!=old.commander_fighter || g.commander_trader!=old.commander_trader ||
            g.commander_engineer!=old.commander_engineer);
        memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
        assert(st_save_load_slots(&loaded,ram) && sum(&loaded)==sum(&g));
    }
    fresh(2u);g.commander_pilot=g.commander_fighter=g.commander_trader=g.commander_engineer=10u;
    st_crew_refresh(&g);encounter(ST_ENC_BOTTLE_OLD);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_DRINK)==ST_ENC_OUTCOME_TONIC_OLD && sum(&g)==40u);
}
static void test_marie(void){
    uint8_t i;
    fresh(2u);encounter(ST_ENC_MARIE);
    assert(g.encounter.session.opponent.cargo[ST_GOOD_CRYSTALS]==5u);
    for(i=0u;i<5u;i++)assert(st_game_encounter_action(&g,ST_ENC_ACTION_LOOT)==ST_ENC_OUTCOME_SALVAGED);
    assert(g.cargo[ST_GOOD_CRYSTALS]==5u && g.marie_pending);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_LOOT)==ST_ENC_OUTCOME_INVALID);
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram) && loaded.marie_pending);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_IGNORE)==ST_ENC_OUTCOME_ADVANCED);
    assert(g.encounter.active && g.encounter.kind==ST_ENC_CUSTOMS && !g.marie_pending);
    old=g;assert(st_game_encounter_action(&g,ST_ENC_ACTION_BRIBE)==ST_ENC_OUTCOME_INVALID && !memcmp(&g,&old,sizeof(g)));
    g.cargo[ST_GOOD_BLASTERS]=2u;g.cost_basis[ST_GOOD_BLASTERS]=100u;
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_YIELD)==ST_ENC_OUTCOME_SEIZED);
    assert(!g.encounter.active && !g.cargo[ST_GOOD_CRYSTALS] && !g.cargo[ST_GOOD_BLASTERS] &&
           !g.cost_basis[ST_GOOD_BLASTERS] && g.police_score==-5);
    g=loaded;assert(st_game_encounter_can_jettison(&g));
    (void)st_game_encounter_jettison(&g,ST_GOOD_CRYSTALS,5u);
    assert(!g.marie_pending && !g.cargo[ST_GOOD_CRYSTALS]);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_IGNORE)==ST_ENC_OUTCOME_ADVANCED && !g.encounter.active);
    assert(!st_rare_eligible(&g,ST_ENC_MARIE));
}
static void test_marie_orbit_sale(void){
    uint8_t sold,i;
    /* This route has Marie, a buyer, two passing traders and a seller. */
    fresh(2u);st_game_set_police_score(&g,-6);
    g.current=5u;st_game_quotes(&g);g.galaxy.rng_state=0xe918ace4UL;
    st_game_begin_encounter_route(&g);
    assert(g.encounter.kind==ST_ENC_MARIE);
    for(i=0u;i<2u;i++)assert(st_game_encounter_action(&g,ST_ENC_ACTION_LOOT)==ST_ENC_OUTCOME_SALVAGED);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_IGNORE)==ST_ENC_OUTCOME_ADVANCED);
    assert(g.marie_pending && st_game_encounter_trade_limit(&g,ST_ENC_ACTION_SELL,ST_GOOD_CRYSTALS)==2u);
    old=g;
    for(sold=1u;sold<=2u;sold++){
        g=old;
        assert(st_game_encounter_trade_amount(&g,ST_ENC_ACTION_SELL,ST_GOOD_CRYSTALS,sold)==ST_ENC_OUTCOME_TRADED);
        assert(g.cargo[ST_GOOD_CRYSTALS]==2u-sold && g.marie_pending==(sold==1u));
        for(i=0u;i<2u;i++){
            assert(g.encounter.kind==ST_ENC_TRADER);
            assert(st_game_encounter_action(&g,ST_ENC_ACTION_IGNORE)==ST_ENC_OUTCOME_ADVANCED);
        }
        /* A new purchase cannot revive customs after all the loot was sold. */
        assert(st_game_encounter_trade(&g,ST_ENC_ACTION_BUY,ST_GOOD_CRYSTALS)==ST_ENC_OUTCOME_TRADED);
        assert(g.cargo[ST_GOOD_CRYSTALS]==3u-sold);
        if(sold==1u)assert(g.encounter.active && g.encounter.kind==ST_ENC_CUSTOMS);
        else assert(!g.encounter.active && !g.encounter.arrival_pending);
    }
}
static void start_customs(uint8_t difficulty){
    fresh(difficulty);
    g.weapon[0]=2;
    g.rare_seen=1u;
    g.cargo[ST_GOOD_CRYSTALS]=1u;
    encounter(ST_ENC_CUSTOMS);
    memset(g.encounter.session.opponent.ship.weapon,-1,sizeof(g.encounter.session.opponent.ship.weapon));
}
static void test_customs_hostile(void){
    STEncounterSession *s;
    uint8_t actions[4],selected=0u,n,i,result;
    uint16_t expected_rep;
    uint32_t credits,kills;
    int16_t score;
    start_customs(2u);
    s=&g.encounter.session;
    assert(st_game_encounter_options(&g,actions,&selected)==3u && actions[0]==ST_ENC_ACTION_YIELD);
    /* A shield prevents a one-round win, making the initial transition
     * deterministic without depending on any particular combat roll. */
    s->opponent.ship.shield[0]=2;s->opponent.ship.shield_strength[0]=300u;
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_STILL_FIGHTING);
    assert(g.encounter.kind==ST_ENC_POLICE && s->hostile && g.police_score==-13);
    n=st_game_encounter_options(&g,actions,&selected);
    assert(n==3u && actions[2]==ST_ENC_ACTION_YIELD);
    old=g;assert(st_game_encounter_action(&g,ST_ENC_ACTION_BRIBE)==ST_ENC_OUTCOME_INVALID && !memcmp(&g,&old,sizeof(g)));
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram) && loaded.encounter.kind==ST_ENC_POLICE);
    g=loaded;st_game_set_police_score(&g,-70);s->police_record=-70;
    assert(st_game_encounter_options(&g,actions,&selected)==2u);
    old=g;assert(st_game_encounter_action(&g,ST_ENC_ACTION_YIELD)==ST_ENC_OUTCOME_INVALID && !memcmp(&g,&old,sizeof(g)));
    st_game_set_police_score(&g,-69);s->police_record=-69;
    assert(st_game_encounter_options(&g,actions,&selected)==3u);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_YIELD)==ST_ENC_OUTCOME_ARRESTED);
    assert(!g.encounter.active && g.police_score==-5 && !g.cargo[ST_GOOD_CRYSTALS] && g.days>loaded.days);

    /* Retreat remains ordinary police behavior: allow passing, not
     * surrender or repeated auto-combat. Also accept old CUSTOMS records. */
    for(i=0u;i<2u;i++){
        g=loaded;
        if(i)g.encounter.kind=ST_ENC_CUSTOMS;
        s->opponent.ship.hull=1u;
        st_enc_session_react(s,s->player.hull,10u,roll,&g);
        assert(s->opponent_fleeing && !s->opponent_surrendered);
        assert(st_game_encounter_options(&g,actions,&selected)==2u);
        assert(actions[0]==ST_ENC_ACTION_IGNORE && actions[1]==ST_ENC_ACTION_ATTACK);
        assert(st_game_encounter_back_action(actions,2u)==ST_ENC_ACTION_IGNORE);
        assert(!st_game_encounter_can_repeat(&g,ST_ENC_ACTION_ATTACK));
        old=g;assert(st_game_encounter_action(&g,ST_ENC_ACTION_YIELD)==ST_ENC_OUTCOME_INVALID && !memcmp(&g,&old,sizeof(g)));
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_IGNORE)==ST_ENC_OUTCOME_ADVANCED && !g.encounter.active);
    }
    start_customs(2u);s->opponent.ship.hull=1u;s->opponent.ship.engineer=1u;
    memset(s->opponent.ship.shield,-1,sizeof(s->opponent.ship.shield));
    memset(s->opponent.ship.shield_strength,0,sizeof(s->opponent.ship.shield_strength));
    s->player.fighter=100u;credits=g.credits;kills=g.kills;
    expected_rep=(uint16_t)(g.reputation+1u+(s->opponent.ship.ship_type>>1));
    score=-10;
    for(i=0u;i<100u && g.encounter.active;i++){
        result=st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK);
        score-=3;
        if(result==ST_ENC_OUTCOME_WON)score-=6;
        assert(g.police_score==score);
    }
    assert(!g.encounter.active && g.kills==kills+1u && g.reputation==expected_rep && g.credits==credits);
    /* A first flee has the separate Palm record penalty, even if the
     * Beginner commander immediately escapes. */
    start_customs(0u);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_FLEE)==ST_ENC_OUTCOME_ESCAPED);
    assert(!g.encounter.active && g.police_score==-10);
}
static void test_selection(void){
    uint16_t i,n=0u;uint32_t rng;
    fresh(2u);g.days=10u;rng=g.galaxy.rng_state;
    assert(st_rare_pick(&g)==ST_ENC_NONE && g.galaxy.rng_state==rng);
    g.days=11u;
    for(i=0u;i<10000u;i++)if(st_rare_pick(&g)!=ST_ENC_NONE)++n;
    assert(n>0u && n<100u);
    g.rare_seen=ST_RARE_ALL;
    for(i=0u;i<10000u;i++)assert(st_rare_pick(&g)==ST_ENC_NONE);
}
int main(void){
    test_active_tonic_save();test_visited_save();test_captains();test_tonic();
    test_marie();test_marie_orbit_sale();test_customs_hostile();test_selection();
    puts("PASS: six rare encounters, one-time offers, equipment exchange, skill tonic limits, Marie loot/customs and SRAM");
    return 0;
}
