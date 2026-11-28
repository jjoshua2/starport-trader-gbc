/* Live travel encounter integration tests; SPDX-License-Identifier: GPL-2.0-or-later */
#include "game.h"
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
static void test_patrol(void){
    uint16_t bribe;
    prepare_contact(ST_ENC_POLICE,5u); /* Cybernetic State forbids both controlled goods. */
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_INSPECT)==ST_ENC_OUTCOME_CLEARED);
    assert(!g.encounter.active && g.credits==1000u && g.police_score==0);

    prepare_contact(ST_ENC_POLICE,5u);
    g.cargo[ST_GOOD_BLASTERS]=1u;
    g.cargo[ST_GOOD_CRYSTALS]=1u;
    g.cargo[ST_GOOD_FURS]=1u;
    g.cost_basis[ST_GOOD_BLASTERS]=500u;
    g.cost_basis[ST_GOOD_CRYSTALS]=2000u;
    g.cost_basis[ST_GOOD_FURS]=200u;
    assert(!st_game_encounter_bribe(&g));
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_BRIBE)==ST_ENC_OUTCOME_INVALID);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_INSPECT)==ST_ENC_OUTCOME_SEIZED);
    assert(!g.encounter.active && g.credits<1000u && g.police_score<0);
    assert(!g.cargo[ST_GOOD_BLASTERS] && !g.cost_basis[ST_GOOD_BLASTERS]);
    assert(!g.cargo[ST_GOOD_CRYSTALS] && !g.cost_basis[ST_GOOD_CRYSTALS]);
    assert(g.cargo[ST_GOOD_FURS]==1u && g.cost_basis[ST_GOOD_FURS]==200u);

    prepare_contact(ST_ENC_POLICE,12u); /* Pacifist State bans blasters. */
    g.cargo[ST_GOOD_BLASTERS]=2u;
    g.cargo[ST_GOOD_CRYSTALS]=1u;
    bribe=st_game_encounter_bribe(&g);
    assert(bribe>0u && bribe<1000u);
    g.credits=bribe-1u;
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_BRIBE)==ST_ENC_OUTCOME_INVALID);
    assert(g.encounter.active && g.credits==bribe-1u);
    g.credits=bribe;
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_BRIBE)==ST_ENC_OUTCOME_BRIBED);
    assert(!g.encounter.active && !g.credits && g.police_score==0);
    assert(g.cargo[ST_GOOD_BLASTERS]==2u && g.cargo[ST_GOOD_CRYSTALS]==1u);
}
static void test_pirate_surrender(void){
    prepare_contact(ST_ENC_PIRATE,0u);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_SURRENDER)==ST_ENC_OUTCOME_INVALID);
    g.cargo[ST_GOOD_FURS]=2u;
    g.cost_basis[ST_GOOD_FURS]=500u;
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_SURRENDER)==ST_ENC_OUTCOME_SURRENDERED);
    assert(!g.encounter.active && g.encounter.raided);
    assert(!st_game_hold(&g) && !g.cost_basis[ST_GOOD_FURS] && g.credits==1000u);
}
static void test_orbital_trade(void){
    uint16_t buy,sell,initial_stock;
    STOpponent *trader;
    prepare_contact(ST_ENC_TRADER,12u);
    trader=&g.encounter.session.opponent;
    trader->cargo[ST_GOOD_WATER]=2u;
    trader->cargo[ST_GOOD_BLASTERS]=1u;
    assert(!st_game_encounter_quote(&g,ST_ENC_ACTION_BUY,ST_GOOD_BLASTERS));
    assert(!st_game_encounter_quote(&g,ST_ENC_ACTION_BUY,ST_GOODS));
    initial_stock=g.galaxy.systems[g.current].stock[ST_GOOD_WATER];
    buy=st_game_encounter_quote(&g,ST_ENC_ACTION_BUY,ST_GOOD_WATER);
    assert(buy>0u);
    g.credits=buy-1u;
    assert(st_game_encounter_trade(&g,ST_ENC_ACTION_BUY,ST_GOOD_WATER)==ST_ENC_OUTCOME_INVALID);
    assert(g.credits==buy-1u && trader->cargo[ST_GOOD_WATER]==2u && !g.cargo[ST_GOOD_WATER]);
    g.credits=1000u;
    g.cargo[ST_GOOD_FURS]=st_game_cargo_bays(&g);
    assert(st_game_encounter_trade(&g,ST_ENC_ACTION_BUY,ST_GOOD_WATER)==ST_ENC_OUTCOME_INVALID);
    g.cargo[ST_GOOD_FURS]=0u;
    assert(st_game_encounter_trade(&g,ST_ENC_ACTION_BUY,ST_GOOD_WATER)==ST_ENC_OUTCOME_TRADED);
    assert(g.cargo[ST_GOOD_WATER]==1u && g.cost_basis[ST_GOOD_WATER]==buy);
    assert(g.credits==1000u-buy && trader->cargo[ST_GOOD_WATER]==1u);
    sell=st_game_encounter_quote(&g,ST_ENC_ACTION_SELL,ST_GOOD_WATER);
    assert(sell>0u && sell<buy);
    assert(st_game_encounter_trade(&g,ST_ENC_ACTION_SELL,ST_GOOD_WATER)==ST_ENC_OUTCOME_TRADED);
    assert(!g.cargo[ST_GOOD_WATER] && !g.cost_basis[ST_GOOD_WATER]);
    assert(g.credits==1000u-buy+sell && trader->cargo[ST_GOOD_WATER]==2u);
    assert(g.galaxy.systems[g.current].stock[ST_GOOD_WATER]==initial_stock);
    assert(g.encounter.active && g.encounter.session.rounds==0u);
    trader->cargo[ST_GOOD_FURS]=st_shiptypes[ST_SHIP_GNAT].cargo_bays-3u;
    g.cargo[ST_GOOD_WATER]=1u;
    assert(st_game_encounter_trade(&g,ST_ENC_ACTION_SELL,ST_GOOD_WATER)==ST_ENC_OUTCOME_INVALID);
    assert(g.cargo[ST_GOOD_WATER]==1u && trader->cargo[ST_GOOD_WATER]==2u);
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
    ship->shield[0]=0;
    ship->shield_strength[0]=1u;
    assert(!st_game_encounter_boarding_yield(&g));
    ship->shield_strength[0]=0u;
    assert(st_game_encounter_boarding_yield(&g)==2u);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_BOARD)==ST_ENC_OUTCOME_BOARDED);
    assert(!g.encounter.active && g.cargo[ST_GOOD_WATER]==3u);
    assert(!g.cargo[ST_GOOD_BLASTERS] && g.cost_basis[ST_GOOD_WATER]==50u);
    assert(g.credits==1000u && !g.reputation && !g.police_score);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_BOARD)==ST_ENC_OUTCOME_INVALID);
}
static void test_trader_flight(void){
    STEncounterSession *s;
    int16_t record;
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
    s->player.weapon[0]=0;
    memset(s->opponent.ship.weapon,-1,sizeof(s->opponent.ship.weapon));
    s->opponent.cargo[ST_GOOD_FURS]=1u;
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_STILL_FIGHTING);
    assert(s->hostile && s->opponent_fleeing && g.police_score<0);
    assert(g.encounter.active && g.hull==s->player.max_hull);
    assert(!st_game_encounter_boarding_yield(&g));
    s->opponent.ship.hull=50u;
    record=g.police_score;
    assert(st_game_encounter_boarding_yield(&g)==1u);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_BOARD)==ST_ENC_OUTCOME_BOARDED);
    assert(!g.encounter.active && g.cargo[ST_GOOD_FURS]==1u);
    assert(g.police_score==record-2 && g.credits==1000u && !g.reputation);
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
        for(i=0;i<150u && g.encounter.active;i++)
            (void)st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK);
        assert(!g.encounter.active && !g.game_over);
        assert(g.credits>prior && g.reputation>0u && g.police_score>0);
    }
    test_patrol();
    test_pirate_surrender();
    test_orbital_trade();
    test_boarding();
    test_trader_flight();
    printf("PASS: %u contacts, escape, bounty, inspections, surrender, trade and boarding\n",contacts);
    return 0;
}
