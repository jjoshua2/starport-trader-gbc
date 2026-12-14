/* Live travel encounter integration tests; SPDX-License-Identifier: GPL-2.0-or-later */
#include "lifetime.h"
#include "game.h"
#include "campaign.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g;
static uint8_t near_world(const STGame *s){
    uint8_t i;
    for(i=0;i<ST_SYSTEMS;i++)if(i!=s->current &&
        st_travel_distance(&s->galaxy.systems[s->current],&s->galaxy.systems[i])<=s->fuel)
        return i;
    return s->current;
}
static void prepare_contact(uint8_t kind,uint8_t politics){
    assert(st_game_new(&g,7654321u,2u));
    g.galaxy.systems[g.current].market.politics=politics;
    g.encounter.active=1u;
    g.encounter.kind=kind;
    g.encounter.session.opponent.kind=kind;
    g.encounter.session.opponent.ship.ship_type=ST_SHIP_GNAT;
    memset(g.encounter.session.opponent.gadget,-1,sizeof(g.encounter.session.opponent.gadget));
    g.encounter.session.hostile=kind==ST_ENC_PIRATE;
}
static void test_round_focus(void){
    STGame before;
    STEncounterSession *s;
    uint8_t actions[4],count,good=0u;
    prepare_contact(ST_ENC_PIRATE,0u);
    s=&g.encounter.session;
    s->opponent.ship.hull=50u;
    count=st_game_encounter_options(&g,actions,&good);
    assert(st_game_encounter_action_index(actions,count,ST_ENC_ACTION_FLEE)==1u);
    assert(st_game_encounter_action_index(actions,count,ST_ENC_ACTION_BRIBE)==ST_ENC_ACTION_NO_SHORTCUT);
    before=g;
    assert(st_game_encounter_round_focus(&g,ST_ENC_ACTION_FLEE)==1u);
    assert(st_game_encounter_round_focus(&g,ST_ENC_ACTION_ATTACK)==0u);
    assert(!memcmp(&g,&before,sizeof(g)));
    s->opponent_fleeing=1u;
    assert(st_game_encounter_round_focus(&g,ST_ENC_ACTION_ATTACK)==0u);
    s->opponent_surrendered=1u;
    assert(st_game_encounter_round_focus(&g,ST_ENC_ACTION_ATTACK)==0u);
    s->phase=ST_ENC_WON;
    count=st_game_encounter_options(&g,actions,&good);
    assert(st_game_encounter_action_index(actions,count,ST_ENC_ACTION_ATTACK)==ST_ENC_ACTION_NO_SHORTCUT);
}
static void test_paid_bounty_receipt(void){
    static const uint8_t kinds[]={ST_ENC_PIRATE,ST_ENC_POLICE,ST_ENC_TRADER,ST_ENC_MANTIS,
        ST_ENC_MONSTER,ST_ENC_DRAGONFLY,ST_ENC_SCARAB};
    static const int16_t records[]={0,-5,-6};
    static const uint32_t credits[]={1000u,ST_MAX_CREDITS-7u,ST_MAX_CREDITS};
    STGame before,trial;
    uint8_t k,r,c;
    uint32_t seed;
    for(k=0u;k<sizeof(kinds);k++)for(r=0u;r<3u;r++)for(c=0u;c<3u;c++){
        STEncounterSession *s;
        uint16_t expected;
        prepare_contact(kinds[k],0u);s=&g.encounter.session;
        g.credits=credits[c];g.police_score=records[r];
        s->police_record=records[r];s->difficulty=g.difficulty;s->hostile=1u;
        s->opponent.ship.hull=1u;s->opponent.ship.max_hull=100u;
        s->opponent.ship.ship_size=1u;s->opponent.ship.pilot=10u;
        s->opponent.ship.fighter=s->opponent.ship.engineer=1u;
        memset(s->opponent.ship.weapon,-1,sizeof(s->opponent.ship.weapon));
        memset(s->opponent.ship.shield,-1,sizeof(s->opponent.ship.shield));
        s->player.ship_type=g.ship_type;s->player.ship_size=1u;
        s->player.hull=g.hull;s->player.max_hull=st_game_hull_max(&g);
        s->player.pilot=1u;s->player.fighter=5u;s->player.engineer=1u;
        memcpy(s->player.weapon,g.weapon,sizeof(g.weapon));
        memcpy(s->player.shield,g.shield,sizeof(g.shield));
        expected=kinds[k]==ST_ENC_PIRATE && records[r]>=-5?st_enc_opponent_bounty(&s->opponent):0u;
        if(expected>ST_MAX_CREDITS-g.credits)expected=(uint16_t)(ST_MAX_CREDITS-g.credits);
        for(seed=1u;seed<1000u;seed++){
            g.galaxy.rng_state=seed;trial=g;
            if(st_game_encounter_action(&trial,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_WON)break;
        }
        assert(seed<1000u && st_game_encounter_paid_bounty()==expected);
        assert(trial.credits==credits[c]+expected);
        before=trial;
        /* Reading the receipt cannot spend credits, draw RNG or mutate a save. */
        assert(st_game_encounter_paid_bounty()==expected && !memcmp(&trial,&before,sizeof(trial)));
        /* A refused action retires the receipt, including null/inactive games. */
        assert(st_game_encounter_action(0,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_INVALID);
        assert(!st_game_encounter_paid_bounty());
        before=trial;trial.encounter.active=0u;g=trial;
        assert(st_game_encounter_action(&trial,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_INVALID);
        assert(!st_game_encounter_paid_bounty() && !memcmp(&trial,&g,sizeof(g)));
        trial=before;
        if(trial.encounter.active){
            assert(st_game_encounter_action(&trial,ST_ENC_ACTION_IGNORE)==ST_ENC_OUTCOME_ADVANCED);
            assert(!st_game_encounter_paid_bounty());
        }
    }
}
static void test_continuous_policy(void){
    STGame before;
    STEncounterSession *s;
    prepare_contact(ST_ENC_PIRATE,0u);
    s=&g.encounter.session;
    s->opponent.ship.hull=100u;
    memcpy(s->player.weapon,g.weapon,sizeof(g.weapon));
    assert(!st_game_encounter_can_repeat(&g,ST_ENC_ACTION_ATTACK));
    g.preferences|=ST_PREF_CONTINUOUS;
    before=g;
    assert(st_game_encounter_can_repeat(&g,ST_ENC_ACTION_ATTACK));
    assert(st_game_encounter_can_repeat(&g,ST_ENC_ACTION_FLEE));
    assert(!st_game_encounter_can_repeat(&g,ST_ENC_ACTION_IGNORE));
    assert(!memcmp(&g,&before,sizeof(g)));
    g.hull=st_game_hull_max(&g)/4u;
    assert(!st_game_encounter_can_repeat(&g,ST_ENC_ACTION_ATTACK));
    assert(!st_game_encounter_can_repeat(&g,ST_ENC_ACTION_FLEE));
    g=before;s->opponent_fleeing=1u;
    assert(!st_game_encounter_can_repeat(&g,ST_ENC_ACTION_ATTACK));
    s->opponent_surrendered=1u;
    assert(!st_game_encounter_can_repeat(&g,ST_ENC_ACTION_FLEE));
    g=before;s->phase=ST_ENC_WON;
    assert(!st_game_encounter_can_repeat(&g,ST_ENC_ACTION_ATTACK));
    g=before;g.encounter.active=0u;
    assert(!st_game_encounter_can_repeat(&g,ST_ENC_ACTION_FLEE));
    g=before;s->hostile=0u;
    assert(!st_game_encounter_can_repeat(&g,ST_ENC_ACTION_ATTACK));
    g=before;memset(s->player.weapon,-1,sizeof(s->player.weapon));
    assert(!st_game_encounter_can_repeat(&g,ST_ENC_ACTION_ATTACK));
    assert(st_game_encounter_can_repeat(&g,ST_ENC_ACTION_FLEE));
    g=before;g.encounter.kind=ST_ENC_POLICE;
    assert(!st_game_encounter_can_repeat(&g,ST_ENC_ACTION_ATTACK));
}
static void test_observed_safety(void){
    STGame before;
    uint8_t i;
    static const uint8_t thresholds[]={35u,15u,25u,50u};
    prepare_contact(ST_ENC_PIRATE,0u);
    g.preferences|=ST_PREF_CONTINUOUS;
    for(i=0;i<4u;i++){
        uint16_t limit;
        g.combat_options=i;
        assert(st_game_auto_hull_percent(&g)==thresholds[i]);
        limit=(uint16_t)((uint32_t)st_game_hull_max(&g)*thresholds[i]/100u);
        g.hull=limit+1u;
        assert(st_game_auto_pause(&g,g.hull,0u)==ST_AUTO_PAUSE_NONE);
        g.hull=limit;
        assert(st_game_auto_pause(&g,g.hull,0u)==ST_AUTO_PAUSE_HULL);
    }
    g.combat_options=0u;
    g.hull=st_game_hull_max(&g);
    memset(g.shield,-1,sizeof(g.shield));
    g.shield[0]=0;g.shield_strength[0]=0u;
    assert(st_game_shield_total(&g,1u)==100u);
    before=g;
    assert(st_game_auto_pause(&g,g.hull,1u)==ST_AUTO_PAUSE_SHIELD);
    assert(st_game_auto_pause(&g,g.hull,0u)==ST_AUTO_PAUSE_NONE);
    assert(!memcmp(&before,&g,sizeof(g)));
    g.combat_options=ST_COMBAT_NO_SHIELD_STOP;
    assert(st_game_auto_pause(&g,g.hull,1u)==ST_AUTO_PAUSE_NONE);
    g.combat_options=0u;
    g.hull=st_game_hull_max(&g)-st_game_hull_max(&g)/4u;
    assert(st_game_auto_pause(&g,st_game_hull_max(&g)-1u,0u)==ST_AUTO_PAUSE_NONE);
    assert(st_game_auto_pause(&g,st_game_hull_max(&g),0u)==ST_AUTO_PAUSE_HEAVY);
    g.combat_options=ST_COMBAT_NO_HEAVY_STOP;
    assert(st_game_auto_pause(&g,st_game_hull_max(&g),0u)==ST_AUTO_PAUSE_NONE);
    st_game_combat_preset(&g,0u);
    assert(st_game_auto_hull_percent(&g)==50u && st_game_auto_period(&g)==45u);
    st_game_combat_preset(&g,2u);
    assert(st_game_auto_hull_percent(&g)==15u && st_game_auto_period(&g)==ST_AUTO_FAST_FRAMES);
    assert((g.combat_options&(ST_COMBAT_NO_HEAVY_STOP|ST_COMBAT_NO_SHIELD_STOP))==12u);
    st_game_combat_preset(&g,1u);
    assert(!g.combat_options && st_game_auto_period(&g)==30u);
    assert(g.preferences&ST_PREF_CONTINUOUS);
}
static void test_unarmed_attack(void){
    STGame before;uint8_t i,posture,armed,count,good,actions[4],offered[4],n;
    const uint8_t kinds[]={ST_ENC_PIRATE,ST_ENC_POLICE,ST_ENC_TRADER,ST_ENC_CUSTOMS,
        ST_ENC_AHAB,ST_ENC_CONRAD,ST_ENC_HUIE,ST_ENC_MANTIS,ST_ENC_SCARAB};
    for(i=0u;i<sizeof(kinds);i++)for(posture=0u;posture<4u;posture++){
        prepare_contact(kinds[i],12u);
        g.encounter.session.hostile=(uint8_t)(posture!=0u);
        g.encounter.session.opponent_fleeing=(uint8_t)(posture>=2u);
        g.encounter.session.opponent_surrendered=(uint8_t)(posture==3u);
        g.encounter.session.opponent.ship.hull=50u;
        g.encounter.session.opponent.ship.max_hull=100u;
        g.encounter.session.opponent.cargo[ST_GOOD_WATER]=2u;
        g.preferences|=ST_PREF_CONTINUOUS;
        good=0u;n=st_game_encounter_options(&g,offered,&good);
        for(armed=0u;armed<2u;armed++){
            memset(g.weapon,-1,sizeof(g.weapon));
            if(armed)g.weapon[0]=0;
            memcpy(g.encounter.session.player.weapon,g.weapon,sizeof(g.weapon));
            before=g;
            count=st_game_encounter_options(&g,actions,&good);
            assert(count==n && !memcmp(actions,offered,n)); /* Never shift another action. */
            assert(st_game_encounter_action_index(actions,count,ST_ENC_ACTION_ATTACK)!=ST_ENC_ACTION_NO_SHORTCUT);
            assert(st_game_encounter_action_status(&g,ST_ENC_ACTION_ATTACK)==
                (armed?ST_ENC_READY:ST_ENC_NO_WEAPONS));
            if(!armed){
                assert(!st_game_encounter_needs_confirmation(&g,ST_ENC_ACTION_ATTACK));
                assert(!st_game_encounter_can_repeat(&g,ST_ENC_ACTION_ATTACK));
                assert(st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_INVALID);
            }
            assert(!memcmp(&g,&before,sizeof(g))); /* RNG, round, record, rare news, all game bytes. */
            assert(st_game_encounter_back_action(actions,count)==
                (posture==3u && (kinds[i]==ST_ENC_PIRATE || kinds[i]==ST_ENC_TRADER)?ST_ENC_ACTION_NO_SHORTCUT:
                 posture>=2u || (!posture && kinds[i]!=ST_ENC_POLICE && kinds[i]!=ST_ENC_CUSTOMS)?ST_ENC_ACTION_IGNORE:
                 ST_ENC_ACTION_FLEE));
        }
    }
}
static void test_bribe_availability(void){
    STGame before;
    uint8_t reserve,i,boundary;
    uint16_t quote;
    for(reserve=0u;reserve<2u;reserve++){
        prepare_contact(ST_ENC_POLICE,12u);
        if(reserve){g.preferences|=ST_PREF_RESERVE;g.services.crew_roles=1u<<ST_SKILL_PILOT;}
        /* Bribe depends on net worth. Find the exact affordable boundary
         * using the actual quote, then test its neighboring credit values. */
        for(i=0u;i<10u;i++)g.credits=st_game_encounter_bribe(&g);
        quote=st_game_encounter_bribe(&g);
        assert(quote && g.credits==quote);
        for(boundary=0u;boundary<3u;boundary++){
            g.credits=quote-1u+boundary;
            before=g;
            assert(st_game_encounter_bribe(&g)==quote);
            assert(st_game_encounter_action_status(&g,ST_ENC_ACTION_BRIBE)==
                (boundary?ST_ENC_READY:ST_ENC_NO_CREDITS));
            assert(st_game_encounter_needs_confirmation(&g,ST_ENC_ACTION_BRIBE)==(boundary!=0u));
            assert(!memcmp(&g,&before,sizeof(g)));
            if(!boundary){
                assert(st_game_encounter_action(&g,ST_ENC_ACTION_BRIBE)==ST_ENC_OUTCOME_INVALID);
                assert(!memcmp(&g,&before,sizeof(g)));
            }
        }
        g.credits=quote;
        if(reserve)assert(st_game_spendable(&g)<quote);
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_BRIBE)==ST_ENC_OUTCOME_BRIBED);
        assert(!g.credits && !g.encounter.active);
    }
}
static void test_confirmations(void){
    STGame before;
    prepare_contact(ST_ENC_POLICE,12u);
    before=g;
    assert(st_game_encounter_needs_confirmation(&g,ST_ENC_ACTION_ATTACK));
    assert(st_game_encounter_needs_confirmation(&g,ST_ENC_ACTION_FLEE));
    assert(st_game_encounter_needs_confirmation(&g,ST_ENC_ACTION_BRIBE));
    assert(!st_game_encounter_needs_confirmation(&g,ST_ENC_ACTION_INSPECT));
    assert(!memcmp(&before,&g,sizeof(g)));
    g.cargo[ST_GOOD_CRYSTALS]=1u;
    assert(!st_game_encounter_needs_confirmation(&g,ST_ENC_ACTION_FLEE));
    g.encounter.session.hostile=1u;g.police_score=-10;
    assert(!st_game_encounter_needs_confirmation(&g,ST_ENC_ACTION_ATTACK));
    prepare_contact(ST_ENC_TRADER,5u);
    assert(st_game_encounter_needs_confirmation(&g,ST_ENC_ACTION_ATTACK));
    g.police_score=-1;assert(!st_game_encounter_needs_confirmation(&g,ST_ENC_ACTION_ATTACK));
    g.police_score=0;g.encounter.session.opponent_fleeing=1u;
    assert(!st_game_encounter_needs_confirmation(&g,ST_ENC_ACTION_ATTACK));
    prepare_contact(ST_ENC_PIRATE,0u);
    assert(!st_game_encounter_needs_confirmation(&g,ST_ENC_ACTION_ATTACK));
    prepare_contact(ST_ENC_AHAB,0u);
    assert(st_game_encounter_needs_confirmation(&g,ST_ENC_ACTION_ATTACK));
    prepare_contact(ST_ENC_CUSTOMS,12u);
    assert(st_game_encounter_needs_confirmation(&g,ST_ENC_ACTION_FLEE));
    assert(!st_game_encounter_needs_confirmation(&g,ST_ENC_ACTION_BRIBE));
}
static void test_patrol(void){
    STGame before;
    STArrestQuote arrest;
    uint16_t bribe,sell;
    uint32_t fine,credits,debt;
    int32_t net;
    uint8_t d,gov,actions[4],selected=0u;
    prepare_contact(ST_ENC_POLICE,5u);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_INSPECT)==ST_ENC_OUTCOME_CLEARED);
    assert(!g.encounter.active && g.credits==1000u && g.police_score==1);
    for(d=0u;d<ST_DIFFICULTIES;d++)for(gov=0u;gov<ST_POLITICS;gov++){
        prepare_contact(ST_ENC_POLICE,gov);
        g.difficulty=d;
        g.cargo[ST_GOOD_BLASTERS]=1u;g.cost_basis[ST_GOOD_BLASTERS]=500u;
        g.cargo[ST_GOOD_CRYSTALS]=1u;g.cost_basis[ST_GOOD_CRYSTALS]=2000u;
        g.cargo[ST_GOOD_FURS]=1u;g.cost_basis[ST_GOOD_FURS]=200u;
        g.credits=50u;g.debt=123u;
        st_game_set_police_score(&g,-5);
        sell=g.sell_price[ST_GOOD_WATER];credits=g.credits;debt=g.debt;
        net=st_game_ship_tradein(&g)+(int32_t)credits-(int32_t)debt;
        if(st_politics[gov].bribe){
            uint32_t q=(uint32_t)net/((10UL+5UL*(4u-d))*st_politics[gov].bribe);
            q=((q+99UL)/100UL)*100UL;if(q<100u)q=100u;if(q>10000u)q=10000u;
            assert(st_game_encounter_bribe(&g)==q);
        }else assert(!st_game_encounter_bribe(&g));
        net-=2500L;fine=(uint32_t)net/((6UL-d)*10UL);
        fine=((fine+49UL)/50UL)*50UL;if(fine<100UL)fine=100UL;
        before=g;
        assert(st_game_inspection_fine(&g)==fine && !memcmp(&before,&g,sizeof(g)));
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_INSPECT)==ST_ENC_OUTCOME_SEIZED);
        assert(!g.encounter.active && g.credits==0u && g.debt==debt+fine-credits);
        assert(g.police_score==-6 && g.sell_price[ST_GOOD_WATER]==(uint32_t)sell*90u/100u);
        assert(!g.cargo[ST_GOOD_BLASTERS] && !g.cost_basis[ST_GOOD_BLASTERS]);
        assert(!g.cargo[ST_GOOD_CRYSTALS] && !g.cost_basis[ST_GOOD_CRYSTALS]);
        assert(g.cargo[ST_GOOD_FURS]==1u && g.cost_basis[ST_GOOD_FURS]==200u);
    }
    prepare_contact(ST_ENC_POLICE,12u);
    g.cargo[ST_GOOD_BLASTERS]=2u;g.cargo[ST_GOOD_CRYSTALS]=1u;
    bribe=st_game_encounter_bribe(&g);assert(bribe>=100u && bribe<=1000u);
    g.credits=1u;assert(st_game_encounter_action(&g,ST_ENC_ACTION_BRIBE)==ST_ENC_OUTCOME_INVALID);
    assert(g.encounter.active && g.credits==1u);
    g.credits=1000u;bribe=st_game_encounter_bribe(&g);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_BRIBE)==ST_ENC_OUTCOME_BRIBED);
    assert(!g.encounter.active && g.credits==1000u-bribe && g.police_score==0);
    assert(g.cargo[ST_GOOD_BLASTERS]==2u && g.cargo[ST_GOOD_CRYSTALS]==1u);
    prepare_contact(ST_ENC_POLICE,12u);
    g.encounter.session.hostile=1u;st_game_set_police_score(&g,-10);g.credits=100000UL;
    assert(st_game_encounter_options(&g,actions,&selected)==3u && actions[2]==ST_ENC_ACTION_YIELD);
    before=g;
    assert(!st_game_encounter_bribe(&g));
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_BRIBE)==ST_ENC_OUTCOME_INVALID);
    assert(!memcmp(&before,&g,sizeof(g)));
    st_game_set_police_score(&g,-70);
    assert(st_game_encounter_options(&g,actions,&selected)==2u);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_YIELD)==ST_ENC_OUTCOME_INVALID);
    st_game_set_police_score(&g,-10);
    net=st_game_ship_tradein(&g)+(int32_t)g.credits;
    fine=(1UL+((uint32_t)net/10UL)/500UL)*500UL;
    before=g;
    st_campaign_arrest_quote(&g,0u,&arrest);
    assert(arrest.fine==fine && arrest.days==30u && !memcmp(&before,&g,sizeof(g)));
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_YIELD)==ST_ENC_OUTCOME_ARRESTED);
    assert(g.days==30u && g.police_score==-5 && !g.encounter.active && g.credits==100000UL-fine);
}
static void test_arrest_preview(void){
    STGame before;
    STArrestQuote arrest;
    /* A trafficking fine precedes Wild's arrest. The second charge uses
     * the new record and net worth. The combined fine can exceed 16 bits. */
    prepare_contact(ST_ENC_POLICE,12u);
    g.ship_type=ST_SHIP_GRASSHOPPER;
    g.hull=st_shiptypes[g.ship_type].hull_strength;
    g.fuel=st_shiptypes[g.ship_type].fuel_tanks;
    g.wild.status=1u;g.wild.location=ST_EVENT_NO_LOCATION;
    st_game_set_police_score(&g,-32);
    g.credits=1000000UL;
    g.cargo[ST_GOOD_BLASTERS]=1u;g.cost_basis[ST_GOOD_BLASTERS]=675u;
    before=g;
    assert(st_game_inspection_fine(&g)==10000u);
    st_campaign_arrest_quote(&g,st_game_inspection_fine(&g),&arrest);
    assert(!memcmp(&before,&g,sizeof(g)) && arrest.fine>65535UL && arrest.days==33u);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_INSPECT)==ST_ENC_OUTCOME_ARRESTED);
    assert(g.days==arrest.days && g.credits==before.credits-arrest.fine && g.ship_type==before.ship_type);
    g=before;g.credits=0u;
    st_campaign_arrest_quote(&g,st_game_inspection_fine(&g),&arrest);
    assert(arrest.fine>g.credits);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_INSPECT)==ST_ENC_OUTCOME_ARRESTED);
    assert(g.ship_type==0u && g.days==arrest.days);
}
static void test_pirate_surrender(void){
    prepare_contact(ST_ENC_PIRATE,0u);
    assert(st_game_encounter_blackmail(&g)==500u);
    g.cargo[ST_GOOD_FURS]=2u;
    g.cost_basis[ST_GOOD_FURS]=500u;
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_SURRENDER)==ST_ENC_OUTCOME_SURRENDERED);
    assert(!g.encounter.active && g.encounter.raided);
    assert(!st_game_hold(&g) && !g.cost_basis[ST_GOOD_FURS] && g.credits==1000u);
}
static void test_blackmail_and_limited_plunder(void){
    static const uint32_t balances[]={1000UL,100UL,100000UL,1000000UL,0UL};
    uint8_t i,actions[4],selected=0u;
    uint16_t quote;
    int32_t net;
    uint32_t debt,rng;
    STGame old;
    for(i=0u;i<5u;i++){
        prepare_contact(ST_ENC_PIRATE,0u);
        g.credits=balances[i];g.debt=i==4u?ST_MAX_CREDITS-100u:0u;
        if(i==2u){g.campaign.moon_bought=1u;g.debt=20000UL;}
        debt=g.debt;
        net=(st_game_ship_tradein(&g)+(int32_t)g.credits-(int32_t)g.debt+
             (g.campaign.moon_bought?500000L:0L))/20L;
        quote=net<500L?500u:net>25000L?25000u:(uint16_t)net;
        assert(st_game_encounter_blackmail(&g)==quote);
        assert(st_game_encounter_options(&g,actions,&selected)==3u && actions[2]==ST_ENC_ACTION_SURRENDER);
        rng=g.galaxy.rng_state;
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_SURRENDER)==ST_ENC_OUTCOME_BLACKMAIL);
        assert(!g.encounter.active && g.encounter.raided && g.galaxy.rng_state==rng);
        assert(g.credits==(balances[i]>=quote?balances[i]-quote:0u));
        if(balances[i]<quote)debt+=quote-balances[i];
        if(debt>ST_MAX_CREDITS)debt=ST_MAX_CREDITS;
        assert(g.debt==debt);
    }
    prepare_contact(ST_ENC_PIRATE,0u);
    g.encounter.session.opponent.cargo[ST_GOOD_FOOD]=13u; /* Two free bays. */
    g.cargo[ST_GOOD_WATER]=5u;g.cost_basis[ST_GOOD_WATER]=500u;
    g.cargo[ST_GOOD_FURS]=5u;g.cost_basis[ST_GOOD_FURS]=1500u;
    old=g;
    assert(!st_game_encounter_blackmail(&g));
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_SURRENDER)==ST_ENC_OUTCOME_SURRENDERED);
    assert(st_game_hold(&g)==8u && g.credits==1000u && g.encounter.raided);
    assert(g.cost_basis[ST_GOOD_WATER]==100UL*g.cargo[ST_GOOD_WATER]);
    assert(g.cost_basis[ST_GOOD_FURS]==300UL*g.cargo[ST_GOOD_FURS]);
    /* Extra cargo gadget means all five units are stolen without RNG. */
    g=old;g.encounter.session.opponent.gadget[0]=ST_GADGET_EXTRA_BAYS;
    g.cargo[ST_GOOD_FURS]=0u;g.cost_basis[ST_GOOD_FURS]=0u;
    rng=g.galaxy.rng_state;
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_SURRENDER)==ST_ENC_OUTCOME_SURRENDERED);
    assert(!st_game_hold(&g) && !g.cost_basis[ST_GOOD_WATER] && g.galaxy.rng_state==rng);
    g=old;g.encounter.session.opponent_fleeing=1u;
    old=g;
    assert(!st_game_encounter_can_surrender(&g));
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_SURRENDER)==ST_ENC_OUTCOME_INVALID);
    assert(!memcmp(&old,&g,sizeof(g)));
}
static void prepare_orbital_trade(uint8_t direction){
    prepare_contact(ST_ENC_TRADER,12u);
    g.encounter.orbit_offer=direction;
    assert(st_game_encounter_trade_direction(&g)==direction);
}
static void test_orbital_price(void){
    assert(st_enc_orbit_price(ST_ENC_ACTION_BUY,ST_GOOD_FOOD,120u,10u)==130u);
    assert(st_enc_orbit_price(ST_ENC_ACTION_BUY,ST_GOOD_FOOD,120u,11u)==105u);
    assert(st_enc_orbit_price(ST_ENC_ACTION_SELL,ST_GOOD_FOOD,120u,10u)==110u);
    assert(st_enc_orbit_price(ST_ENC_ACTION_SELL,ST_GOOD_FOOD,120u,11u)==135u);
    /* A sale rounds to the next price step even on an exact multiple. */
    assert(st_enc_orbit_price(ST_ENC_ACTION_SELL,ST_GOOD_FOOD,100u,10u)==95u);
    assert(st_enc_orbit_price(ST_ENC_ACTION_BUY,ST_GOOD_BLASTERS,950u,45u)==1025u);
    assert(st_enc_orbit_price(ST_ENC_ACTION_BUY,ST_GOOD_BLASTERS,950u,46u)==750u);
    assert(st_enc_orbit_price(ST_ENC_ACTION_SELL,ST_GOOD_BLASTERS,950u,45u)==775u);
    assert(st_enc_orbit_price(ST_ENC_ACTION_SELL,ST_GOOD_BLASTERS,950u,46u)==1050u);
    assert(st_enc_orbit_price(ST_ENC_ACTION_BUY,ST_GOOD_FOOD,10u,11u)==90u);
    assert(st_enc_orbit_price(ST_ENC_ACTION_SELL,ST_GOOD_FOOD,65535u,11u)==160u);
    assert(!st_enc_orbit_price(ST_ENC_ACTION_SELL,ST_GOOD_FOOD,0u,10u));
    assert(!st_enc_orbit_price(ST_ENC_ACTION_IGNORE,ST_GOOD_FOOD,120u,10u));
}
static void test_offer_selection(void){
    uint16_t die;
    prepare_contact(ST_ENC_TRADER,12u);
    memset(g.buy_price,0,sizeof(g.buy_price));
    memset(g.sell_price,0,sizeof(g.sell_price));
    memset(g.encounter.session.opponent.cargo,0,sizeof(g.encounter.session.opponent.cargo));
    g.buy_price[ST_GOOD_WATER]=40u;g.sell_price[ST_GOOD_WATER]=38u;
    assert(st_game_choose_orbit_offer(&g,0u)==ST_ENC_ACTION_IGNORE);
    g.encounter.session.opponent.cargo[ST_GOOD_WATER]=1u;
    g.cargo[ST_GOOD_WATER]=1u;
    for(die=0u;die<1000u;die++)assert(st_game_choose_orbit_offer(&g,die)==
        (die<100u?ST_ENC_ACTION_BUY:ST_ENC_ACTION_IGNORE));
    g.cargo[ST_GOOD_WATER]=st_game_cargo_bays(&g);
    assert(st_game_choose_orbit_offer(&g,0u)==ST_ENC_ACTION_SELL);
    g.encounter.session.opponent_fleeing=1u;
    assert(st_game_choose_orbit_offer(&g,0u)==ST_ENC_ACTION_IGNORE);
    g.encounter.session.opponent_fleeing=0u;
    g.police_score=-6;
    assert(st_game_choose_orbit_offer(&g,0u)==ST_ENC_ACTION_IGNORE);
    g.cargo[ST_GOOD_WATER]--;
    g.cargo[ST_GOOD_BLASTERS]=1u;
    g.sell_price[ST_GOOD_BLASTERS]=900u;
    assert(st_game_choose_orbit_offer(&g,0u)==ST_ENC_ACTION_SELL);
}
static void test_orbital_trade(void){
    STGame old;
    uint16_t buy,sell,initial_stock;
    STOpponent *trader;
    uint32_t rng;
    prepare_orbital_trade(ST_ENC_ACTION_BUY);
    trader=&g.encounter.session.opponent;
    g.buy_price[ST_GOOD_WATER]=40u;
    trader->cargo[ST_GOOD_WATER]=2u;
    trader->cargo[ST_GOOD_BLASTERS]=1u;
    assert(!st_game_encounter_quote(&g,ST_ENC_ACTION_BUY,ST_GOOD_BLASTERS));
    assert(!st_game_encounter_quote(&g,ST_ENC_ACTION_BUY,ST_GOODS));
    trader->cargo[ST_GOOD_FURS]=1u;
    g.buy_price[ST_GOOD_FURS]=0u;
    assert(!st_game_encounter_quote(&g,ST_ENC_ACTION_BUY,ST_GOOD_FURS));
    initial_stock=g.galaxy.systems[g.current].stock[ST_GOOD_WATER];
    rng=g.galaxy.rng_state;
    buy=st_game_encounter_quote(&g,ST_ENC_ACTION_BUY,ST_GOOD_WATER);
    assert(buy>0u);
    g.credits=buy-1u;
    assert(st_game_encounter_trade(&g,ST_ENC_ACTION_BUY,ST_GOOD_WATER)==ST_ENC_OUTCOME_INVALID);
    assert(g.credits==buy-1u && trader->cargo[ST_GOOD_WATER]==2u && !g.cargo[ST_GOOD_WATER]);
    g.credits=1000u;
    g.cargo[ST_GOOD_FURS]=st_game_cargo_bays(&g);
    old=g;
    assert(st_game_encounter_trade(&g,ST_ENC_ACTION_BUY,ST_GOOD_WATER)==ST_ENC_OUTCOME_INVALID);
    assert(st_game_encounter_trade_amount(&g,ST_ENC_ACTION_BUY,ST_GOOD_WATER,99u)==ST_ENC_OUTCOME_INVALID);
    assert(!memcmp(&g,&old,sizeof(g)));
    g.cargo[ST_GOOD_FURS]=0u;
    /* A whole quantity is accepted once, with no market quote mutation. */
    assert(st_game_encounter_trade_limit(&g,ST_ENC_ACTION_BUY,ST_GOOD_WATER)==2u);
    assert(st_game_encounter_trade_amount(&g,ST_ENC_ACTION_BUY,ST_GOOD_WATER,99u)==ST_ENC_OUTCOME_TRADED);
    assert(g.cargo[ST_GOOD_WATER]==2u && g.cost_basis[ST_GOOD_WATER]==2u*buy);
    assert(g.credits==1000u-2u*buy && !g.encounter.active);
    assert(st_game_encounter_trade(&g,ST_ENC_ACTION_BUY,ST_GOOD_WATER)==ST_ENC_OUTCOME_INVALID);
    assert(g.buy_price[ST_GOOD_WATER]==40u);
    assert(!trader->cargo[ST_GOOD_WATER]);
    assert(!st_game_encounter_quote(&g,ST_ENC_ACTION_SELL,ST_GOOD_WATER));
    assert(st_game_encounter_trade(&g,ST_ENC_ACTION_SELL,ST_GOOD_WATER)==ST_ENC_OUTCOME_INVALID);
    assert(g.galaxy.rng_state==rng && g.credits==1000u-2u*buy);
    assert(g.galaxy.systems[g.current].stock[ST_GOOD_WATER]==initial_stock);
    assert(!g.encounter.active && g.encounter.session.rounds==0u);

    prepare_orbital_trade(ST_ENC_ACTION_SELL);
    trader=&g.encounter.session.opponent;
    g.sell_price[ST_GOOD_WATER]=38u;
    g.cargo[ST_GOOD_WATER]=2u;
    g.cost_basis[ST_GOOD_WATER]=94u;
    trader->cargo[ST_GOOD_FURS]=st_shiptypes[ST_SHIP_GNAT].cargo_bays;
    old=g;
    assert(st_game_encounter_trade(&g,ST_ENC_ACTION_SELL,ST_GOOD_WATER)==ST_ENC_OUTCOME_INVALID);
    assert(st_game_encounter_trade_amount(&g,ST_ENC_ACTION_SELL,ST_GOOD_WATER,99u)==ST_ENC_OUTCOME_INVALID);
    assert(!memcmp(&g,&old,sizeof(g)));
    assert(g.cargo[ST_GOOD_WATER]==2u && !trader->cargo[ST_GOOD_WATER] && g.credits==1000u);
    --trader->cargo[ST_GOOD_FURS];
    sell=st_game_encounter_quote(&g,ST_ENC_ACTION_SELL,ST_GOOD_WATER);
    assert(sell>0u && st_game_encounter_trade_amount(&g,ST_ENC_ACTION_SELL,ST_GOOD_WATER,99u)==ST_ENC_OUTCOME_TRADED);
    assert(g.cargo[ST_GOOD_WATER]==1u && g.cost_basis[ST_GOOD_WATER]==47u);
    assert(st_lifetime_read(&g,ST_MARGIN)==(uint32_t)sell-47u);
    assert(trader->cargo[ST_GOOD_WATER]==1u && g.credits==1000u+sell && !g.encounter.active);
    assert(g.sell_price[ST_GOOD_WATER]==38u);
    assert(!st_game_encounter_quote(&g,ST_ENC_ACTION_BUY,ST_GOOD_WATER));

    prepare_orbital_trade(ST_ENC_ACTION_BUY);
    g.galaxy.systems[g.current].market.politics=0u;
    g.buy_price[ST_GOOD_BLASTERS]=950u;
    g.buy_price[ST_GOOD_WATER]=40u;
    g.encounter.session.opponent.cargo[ST_GOOD_BLASTERS]=1u;
    g.encounter.session.opponent.cargo[ST_GOOD_WATER]=1u;
    assert(!st_game_encounter_quote(&g,ST_ENC_ACTION_BUY,ST_GOOD_BLASTERS));
    g.police_score=-6;
    assert(st_game_encounter_quote(&g,ST_ENC_ACTION_BUY,ST_GOOD_BLASTERS));
    assert(!st_game_encounter_quote(&g,ST_ENC_ACTION_BUY,ST_GOOD_WATER));
}
static void test_single_orbit_good(void){
    uint8_t i,selected=0u,other=0u,n=0u,seen=0u;uint16_t quote;uint32_t rng;
    for(i=0u;i<40u;i++){
        prepare_orbital_trade(ST_ENC_ACTION_BUY);
        g.days=i;g.buy_price[ST_GOOD_WATER]=40u;g.buy_price[ST_GOOD_FURS]=250u;
        g.encounter.session.opponent.cargo[ST_GOOD_WATER]=2u;
        g.encounter.session.opponent.cargo[ST_GOOD_FURS]=2u;
        rng=g.galaxy.rng_state;
        assert(st_game_encounter_select_good(&g,ST_ENC_ACTION_BUY,1u,0u,&selected));
        assert(selected==ST_GOOD_WATER || selected==ST_GOOD_FURS);
        seen|=(uint8_t)(1u<<selected);
        assert(st_game_encounter_select_good(&g,ST_ENC_ACTION_BUY,1u,1u,&other) && other==selected);
        quote=st_game_encounter_quote(&g,ST_ENC_ACTION_BUY,selected);
        assert(quote && !st_game_encounter_quote(&g,ST_ENC_ACTION_BUY,selected==ST_GOOD_WATER?ST_GOOD_FURS:ST_GOOD_WATER));
        assert(st_game_encounter_trade_amount(&g,ST_ENC_ACTION_BUY,selected,0u)==ST_ENC_OUTCOME_INVALID);
        assert(g.galaxy.rng_state==rng && g.credits==1000u);
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_IGNORE)==ST_ENC_OUTCOME_ADVANCED);
        assert(!g.encounter.active && !st_game_hold(&g) && g.credits==1000u);
        ++n;
    }
    assert(n==40u && seen==((1u<<ST_GOOD_WATER)|(1u<<ST_GOOD_FURS)));
}
static void test_boarding(void){
    STEncounterSession *s;
    STEncounterShip *ship;
    prepare_contact(ST_ENC_PIRATE,12u);
    s=&g.encounter.session;
    ship=&s->opponent.ship;
    ship->max_hull=100u;
    ship->hull=50u;
    s->opponent.cargo[ST_GOOD_WATER]=4u;
    s->opponent.cargo[ST_GOOD_BLASTERS]=2u;
    g.cargo[ST_GOOD_WATER]=1u;
    g.cost_basis[ST_GOOD_WATER]=50u;
    g.cargo[ST_GOOD_FURS]=st_game_cargo_bays(&g)-3u;
    assert(!st_game_encounter_boarding_yield(&g));
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_BOARD)==ST_ENC_OUTCOME_INVALID);
    s->opponent_fleeing=1u;
    ship->hull=51u;
    assert(!st_game_encounter_boarding_yield(&g));
    ship->hull=50u;
    assert(!st_game_encounter_boarding_yield(&g)); /* Flight isn't surrender. */
    s->opponent_surrendered=1u;
    ship->hull=65u; /* Relative damage, not half catalog hull. */
    ship->shield[0]=0;ship->shield_strength[0]=1u;
    assert(st_game_encounter_boarding_yield(&g)==2u);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_BOARD)==ST_ENC_OUTCOME_BOARDED);
    assert(g.encounter.active && g.encounter.session.phase==ST_ENC_BOARDING);
    assert(g.police_score==-1 && st_game_encounter_plunder_limit(&g,ST_GOOD_BLASTERS)==2u);
    /* Redrawing the action list while choosing our own cargo must not
     * snap the cursor to the other ship's next available good. */
    {
        uint8_t actions[4],selected=ST_GOOD_FURS;
        assert(st_game_encounter_options(&g,actions,&selected)==3u);
        assert(actions[1]==ST_ENC_ACTION_PLUNDER && actions[2]==ST_ENC_ACTION_JETTISON);
        assert(selected==ST_GOOD_FURS);
        assert(st_game_encounter_select_good(&g,actions[1],1u,0u,&selected));
        assert(selected==ST_GOOD_BLASTERS);
    }
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_BOARD)==ST_ENC_OUTCOME_INVALID);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_INVALID);
    assert(st_game_encounter_plunder(&g,ST_GOOD_BLASTERS,1u)==ST_ENC_OUTCOME_SALVAGED);
    assert(st_game_encounter_plunder(&g,ST_GOOD_WATER,9u)==ST_ENC_OUTCOME_SALVAGED);
    assert(g.cargo[ST_GOOD_BLASTERS]==1u && g.cargo[ST_GOOD_WATER]==2u && g.cost_basis[ST_GOOD_WATER]==50u);
    assert(g.credits==1000u && !g.reputation && g.police_score==-1);
    assert(!st_game_encounter_plunder_limit(&g,ST_GOOD_WATER));
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_IGNORE)==ST_ENC_OUTCOME_ADVANCED && !g.encounter.active);
}
static void test_back_shortcut(void){
    uint8_t kind,actions[4],count,good=0u;
    const uint8_t kinds[]={ST_ENC_PIRATE,ST_ENC_TRADER,ST_ENC_POLICE};
    for(kind=0u;kind<sizeof(kinds);kind++){
        prepare_contact(kinds[kind],5u);
        g.encounter.session.hostile=1u;
        count=st_game_encounter_options(&g,actions,&good);
        assert(st_game_encounter_back_action(actions,count)==ST_ENC_ACTION_FLEE);
        g.encounter.session.opponent_fleeing=1u;
        count=st_game_encounter_options(&g,actions,&good);
        assert(count==2u && actions[0]==ST_ENC_ACTION_IGNORE && actions[1]==ST_ENC_ACTION_ATTACK);
        assert(st_game_encounter_back_action(actions,count)==ST_ENC_ACTION_IGNORE);
        g.encounter.session.player.hull=g.hull;
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_IGNORE)==ST_ENC_OUTCOME_ADVANCED);
        assert(!g.encounter.active);
    }
    prepare_contact(ST_ENC_TRADER,5u);
    count=st_game_encounter_options(&g,actions,&good);
    assert(st_game_encounter_back_action(actions,count)==ST_ENC_ACTION_IGNORE);
    g.encounter.session.hostile=1u;g.encounter.session.opponent_fleeing=1u;
    g.encounter.session.opponent_surrendered=1u;g.encounter.session.opponent.ship.hull=1u;
    count=st_game_encounter_options(&g,actions,&good);
    assert(count==2u && actions[0]==ST_ENC_ACTION_BOARD);
    assert(st_game_encounter_back_action(actions,count)==ST_ENC_ACTION_NO_SHORTCUT);
    g.encounter.session.phase=ST_ENC_BOARDING;
    count=st_game_encounter_options(&g,actions,&good);
    assert(st_game_encounter_back_action(actions,count)==ST_ENC_ACTION_IGNORE);
}
static void test_trader_flight(void){
    STEncounterSession *s;
    int16_t record;
    uint16_t sell;
    prepare_contact(ST_ENC_TRADER,5u);
    s=&g.encounter.session;
    s->opponent.ship.max_hull=100u;
    s->opponent.ship.hull=100u;
    s->opponent.ship.pilot=1u;
    s->opponent.ship.fighter=1u;
    s->opponent.ship.engineer=1u;
    s->opponent.ship.ship_size=1u;
    memset(s->opponent.ship.shield,-1,sizeof(s->opponent.ship.shield));
    s->player=s->opponent.ship;
    s->player.hull=g.hull;
    s->player.fighter=5u;
    s->player.pilot=10u; /* A pilot of 1 always loses the original escape roll. */
    s->player.weapon[0]=0;
    memset(s->opponent.ship.weapon,-1,sizeof(s->opponent.ship.weapon));
    s->opponent.cargo[ST_GOOD_FURS]=1u;
    sell=g.sell_price[ST_GOOD_WATER];
    assert(sell>0u);
    /* Choose a deterministic roll sequence that does not let the fleeing
     * trader immediately escape, without changing production probabilities. */
    {STGame initial=g;uint32_t seed;
     for(seed=1u;seed<=512u;seed++){
        g=initial;g.galaxy.rng_state=seed;
        if(st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_STILL_FIGHTING)break;
     }
     assert(seed<=512u);
    }
    assert(s->hostile && s->opponent_fleeing && g.police_score==-5);
    assert(g.sell_price[ST_GOOD_WATER]==sell);
    assert(g.encounter.active && g.hull==s->player.max_hull);
    assert(!st_game_encounter_boarding_yield(&g));
    s->opponent.ship.hull=65u;s->opponent_surrendered=1u;
    record=g.police_score;
    assert(st_game_encounter_boarding_yield(&g)==1u);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_BOARD)==ST_ENC_OUTCOME_BOARDED);
    assert(st_game_encounter_plunder(&g,ST_GOOD_FURS,1u)==ST_ENC_OUTCOME_SALVAGED);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_IGNORE)==ST_ENC_OUTCOME_ADVANCED);
    assert(!g.encounter.active && g.cargo[ST_GOOD_FURS]==1u);
    assert(g.police_score==record-2 && g.credits==1000u && !g.reputation);
    assert(g.sell_price[ST_GOOD_WATER]==(uint32_t)sell*90u/100u); /* Plunder crosses the criminal threshold. */
}
static void test_mantis(void){
    uint8_t d,i;
    uint16_t seed;
    for(d=0u;d<5u;d++){
        uint8_t found=0u;
        for(seed=1u;seed<32u && !found;seed++){
            assert(st_game_new(&g,seed,d));
            g.current=ST_EVENT_GEMULON;
            g.campaign_extra.invasion=ST_INVASION_FAILED;
            st_game_begin_encounter_route(&g);
            found=g.encounter.active;
        }
        assert(found && g.encounter.kind==ST_ENC_MANTIS);
        assert(g.encounter.session.hostile);
        assert(g.encounter.session.opponent.ship.ship_type==ST_SHIP_MANTIS);
        assert(g.encounter.session.opponent.ship.hull==300u);
        for(i=0u;i<ST_GOODS;i++)assert(!g.encounter.session.opponent.cargo[i]);
        g.encounter.ticks_left=0u;
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_GIVE_ARTIFACT)==ST_ENC_OUTCOME_INVALID);
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_SURRENDER)==ST_ENC_OUTCOME_INVALID);
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_IGNORE)==ST_ENC_OUTCOME_INVALID);
        g.campaign.artifact=1u;
        g.cargo[ST_GOOD_FURS]=2u;
        g.cost_basis[ST_GOOD_FURS]=420u;
        assert(st_game_encounter_action(&g,ST_ENC_ACTION_GIVE_ARTIFACT)==ST_ENC_OUTCOME_ARTIFACT_LOST);
        assert(!g.encounter.active && !g.campaign.artifact);
        assert(g.cargo[ST_GOOD_FURS]==2u && g.cost_basis[ST_GOOD_FURS]==420u);
        assert(g.credits==1000u && !g.police_score);
    }
    /* A destroyed Mantis awards reputation, not a pirate bounty or police score. */
    prepare_contact(ST_ENC_MANTIS,0u);
    g.encounter.session.hostile=1u;
    g.encounter.session.opponent.ship.ship_type=ST_SHIP_MANTIS;
    g.encounter.session.opponent.ship.hull=1u;
    g.encounter.session.opponent.ship.max_hull=300u;
    memset(g.encounter.session.opponent.ship.weapon,-1,sizeof(g.encounter.session.opponent.ship.weapon));
    memset(g.encounter.session.opponent.ship.shield,-1,sizeof(g.encounter.session.opponent.ship.shield));
    g.encounter.session.player.hull=g.hull;
    g.encounter.session.player.max_hull=g.hull;
    g.encounter.session.player.fighter=10u;
    g.encounter.session.player.engineer=10u;
    g.encounter.session.player.pilot=10u;
    memset(g.encounter.session.player.weapon,-1,sizeof(g.encounter.session.player.weapon));
    memset(g.encounter.session.player.shield,-1,sizeof(g.encounter.session.player.shield));
    g.encounter.session.player.weapon[0]=0;
    for(i=0u;i<100u && g.encounter.active;i++)
        (void)st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK);
    assert(!g.encounter.active && g.reputation==7u && g.credits==1000u && !g.police_score);
}
int main(void){
    uint16_t contacts=0;
    uint8_t seed;
    assert(st_game_new(&g,7654321u,2u));
    assert(!g.encounter.active && g.encounter.ticks_left==0u);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_INVALID);
    for(seed=0;seed<30u;seed++){
        uint8_t tries=0;
        assert(st_game_new(&g,1234u+seed*971u,2u));
        g.galaxy.systems[g.current].market.politics=0u;
        st_game_begin_encounter_route(&g);
        while(g.encounter.active && tries++<ST_ROUTE_ROLLS+1u){
            uint8_t result;
            STEncounterState *e=&g.encounter;
            uint16_t old_hull=g.hull;
            assert(e->kind>=ST_ENC_PIRATE && e->kind<=ST_ENC_TRADER);
            assert(e->session.opponent.ship.ship_type<ST_BUYABLE_SHIPS);
            assert(e->session.opponent.ship.hull>0u);
            contacts++;
            if(e->kind==ST_ENC_PIRATE){
                /* Beginner level originally guarantees an unscathed escape. */
                g.difficulty=ST_ENC_BEGINNER;
                e->session.difficulty=ST_ENC_BEGINNER;
                result=st_game_encounter_action(&g,ST_ENC_ACTION_FLEE);
                assert(result==ST_ENC_OUTCOME_ESCAPED);
                assert(g.hull==old_hull);
                g.difficulty=ST_ENC_NORMAL;
            }else{
                result=st_game_encounter_action(&g,ST_ENC_ACTION_IGNORE);
                assert(result==ST_ENC_OUTCOME_ADVANCED);
            }
            assert(!g.game_over);
        }
    }
    assert(contacts>0);
    assert(st_game_new(&g,1984321u,2u));
    {uint8_t dest=near_world(&g);
     assert(dest!=g.current);
     assert(st_game_travel(&g,dest)==ST_TRADE_OK);
     assert(g.current==dest && g.encounter.ticks_left<=ST_ROUTE_ROLLS);
    }
    assert(st_game_new(&g,7654321u,2u));
    /* Force simple deterministic pirate opponent with no weapons; player's
     * original Gnat pulse laser can defeat it over repeated fair dice rolls.
     */
    g.encounter.active=1u;
    g.encounter.kind=ST_ENC_PIRATE;
    g.encounter.ticks_left=0u;
    memset(&g.encounter.session,0,sizeof(g.encounter.session));
    g.encounter.session.phase=ST_ENC_ACTIVE;
    g.encounter.session.difficulty=2u;
    g.encounter.session.hostile=1u;
    g.encounter.session.opponent.kind=ST_ENC_PIRATE;
    g.encounter.session.opponent.ship.ship_type=ST_SHIP_GNAT;
    g.encounter.session.opponent.ship.max_hull=100u;
    g.encounter.session.opponent.ship.hull=1u;
    g.encounter.session.opponent.ship.pilot=1u;
    g.encounter.session.opponent.ship.fighter=1u;
    g.encounter.session.opponent.ship.engineer=1u;
    g.encounter.session.opponent.ship.ship_size=1u;
    g.encounter.session.opponent.ship.weapon[0]=-1;
    g.encounter.session.opponent.ship.shield[0]=-1;
    g.encounter.session.player.ship_type=ST_SHIP_GNAT;
    g.encounter.session.player.ship_size=1u;
    g.encounter.session.player.max_hull=100u;
    g.encounter.session.player.hull=g.hull;
    g.encounter.session.player.fighter=5u;
    g.encounter.session.player.pilot=5u;
    g.encounter.session.player.engineer=5u;
    memcpy(g.encounter.session.player.weapon,g.weapon,sizeof(g.weapon));
    assert(st_enc_total_weapons(g.encounter.session.player.weapon,-1,-1)==15u);
    g.encounter.session.player.shield[0]=-1;
    g.encounter.session.police_record=g.police_score;
    {
        uint8_t i;
        uint32_t prior=g.credits;
        for(i=0;i<150u && g.encounter.active && g.encounter.session.phase==ST_ENC_ACTIVE;i++)
            (void)st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK);
        /* A victory may leave a recoverable wreck. Dismiss the salvage
         * screen explicitly rather than relying on an old RNG sequence. */
        if(g.encounter.active && g.encounter.session.phase==ST_ENC_WON)
            assert(st_game_encounter_action(&g,ST_ENC_ACTION_IGNORE)==ST_ENC_OUTCOME_ADVANCED);
        assert(!g.encounter.active && !g.game_over);
        assert(g.credits>prior && g.reputation>0u && g.police_score>0);
    }
    test_mantis();
    test_paid_bounty_receipt();
    test_confirmations();
    test_continuous_policy();
    test_round_focus();
    test_observed_safety();
    test_unarmed_attack();
    test_bribe_availability();
    test_patrol();
    test_arrest_preview();
    test_pirate_surrender();
    test_blackmail_and_limited_plunder();
    test_orbital_price();
    test_offer_selection();
    test_orbital_trade();
    test_single_orbit_good();
    test_boarding();
    test_trader_flight();
    test_back_shortcut();
    printf("PASS: %u contacts, escape, bounty, inspections, surrender, trade and boarding\n",contacts);
    return 0;
}
