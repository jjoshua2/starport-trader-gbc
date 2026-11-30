/* Encounter state must survive SRAM save/reload, including mid-combat.
 * SPDX-License-Identifier: GPL-2.0-or-later.
 */
#include "game.h"
#include "save_codec.h"
#include "news.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame before,after;
static volatile uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static void test_salvage_resume(void){
    STEncounterSession *s;
    uint8_t i,good,result=ST_ENC_OUTCOME_STILL_FIGHTING;
    uint32_t rewarded;
    uint16_t reputation;
    assert(st_game_new(&before,7654321u,0u));
    before.galaxy.systems[before.current].market.politics=12u; /* No blasters. */
    before.encounter.active=1u;
    before.encounter.kind=ST_ENC_PIRATE;
    before.cargo[ST_GOOD_FURS]=2u;
    before.cost_basis[ST_GOOD_FURS]=420u;
    s=&before.encounter.session;
    s->hostile=1u;
    s->difficulty=0u;
    s->opponent.kind=ST_ENC_PIRATE;
    s->opponent.ship.ship_type=ST_SHIP_GNAT;
    s->opponent.ship.ship_size=1u;
    s->opponent.ship.hull=1u;
    s->opponent.ship.max_hull=100u;
    s->opponent.ship.pilot=1u;
    s->opponent.ship.fighter=1u;
    s->opponent.ship.engineer=1u;
    memset(s->opponent.ship.weapon,-1,sizeof(s->opponent.ship.weapon));
    memset(s->opponent.ship.shield,-1,sizeof(s->opponent.ship.shield));
    s->opponent.cargo[ST_GOOD_WATER]=1u;
    s->opponent.cargo[ST_GOOD_FURS]=2u;
    s->opponent.cargo[ST_GOOD_BLASTERS]=1u;
    s->player=s->opponent.ship;
    s->player.hull=before.hull;
    s->player.weapon[0]=0;
    s->player.fighter=5u;
    for(i=0u;i<100u && result==ST_ENC_OUTCOME_STILL_FIGHTING;i++)
        result=st_game_encounter_action(&before,ST_ENC_ACTION_ATTACK);
    assert(result==ST_ENC_OUTCOME_WON && before.encounter.active);
    assert(before.encounter.session.phase==ST_ENC_WON && before.kills==1u);
    assert(before.credits>1000u && before.reputation>0u);
    good=st_game_encounter_wreck_good(&before);
    assert(good<ST_GOODS);
    for(i=0u;i<ST_GOODS;i++)assert(s->opponent.cargo[i]==(i==good?1u:0u));
    rewarded=before.credits;
    reputation=before.reputation;
    st_save_store_slots(ram,&before);

    assert(st_save_load_slots(&after,ram));
    assert(after.encounter.active && after.encounter.session.phase==ST_ENC_WON && after.kills==1u);
    assert(st_game_encounter_action(&after,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_INVALID);
    assert(st_game_encounter_action(&after,ST_ENC_ACTION_SALVAGE)==ST_ENC_OUTCOME_SALVAGED);
    assert(!after.encounter.active);
    for(i=0u;i<ST_GOODS;i++)assert(after.cargo[i]==before.cargo[i]+(i==good?1u:0u));
    assert(!memcmp(after.cost_basis,before.cost_basis,sizeof(before.cost_basis)));
    assert(after.credits==rewarded && after.reputation==reputation);
    assert(st_game_encounter_action(&after,ST_ENC_ACTION_SALVAGE)==ST_ENC_OUTCOME_INVALID);

    assert(st_save_load_slots(&after,ram));
    assert(st_game_encounter_action(&after,ST_ENC_ACTION_IGNORE)==ST_ENC_OUTCOME_ADVANCED);
    assert(!after.encounter.active && !memcmp(after.cargo,before.cargo,sizeof(before.cargo)));
    assert(after.credits==rewarded && after.reputation==reputation);
}
static void test_jettison_resume(void){
    uint8_t d,seen,actions[4],selected;
    uint32_t seed,rng;
    uint16_t quote;
    int16_t expected;
    for(d=0u;d<ST_DIFFICULTIES;d++){
        seen=0u;
        for(seed=1u;seed<=100u && seen!=3u;seed++){
            assert(st_game_new(&before,7654321UL,d));
            before.encounter.active=1u;before.encounter.kind=ST_ENC_PIRATE;
            before.encounter.session.phase=ST_ENC_WON;
            before.encounter.session.opponent.kind=ST_ENC_PIRATE;
            before.encounter.session.opponent.ship.ship_type=ST_SHIP_GNAT;
            before.encounter.session.opponent.cargo[ST_GOOD_WATER]=2u;
            before.cargo[ST_GOOD_FURS]=15u;before.cost_basis[ST_GOOD_FURS]=1500u;
            st_game_set_police_score(&before,-5);
            before.encounter.session.police_record=-5;
            before.galaxy.rng_state=seed;
            quote=before.sell_price[ST_GOOD_WATER];
            assert(st_game_encounter_can_jettison(&before));
            selected=0u;
            assert(st_game_encounter_options(&before,actions,&selected)==3u);
            assert(actions[2]==ST_ENC_ACTION_JETTISON);
            assert(st_game_encounter_select_good(&before,actions[2],1u,0u,&selected));
            assert(selected==ST_GOOD_FURS);
            assert(st_game_encounter_action(&before,ST_ENC_ACTION_SALVAGE)==ST_ENC_OUTCOME_INVALID);
            after=before;
            expected=st_random(&after.galaxy,10u)<d+1u ? -6 : -5;
            rng=after.galaxy.rng_state;
            assert(st_game_encounter_jettison(&before,ST_GOODS,2u)==ST_ENC_OUTCOME_INVALID);
            assert(st_game_encounter_jettison(&before,ST_GOOD_FURS,0u)==ST_ENC_OUTCOME_INVALID);
            assert(before.galaxy.rng_state==seed);
            assert(st_game_encounter_jettison(&before,ST_GOOD_FURS,2u)==
                   (expected==-6 ? ST_ENC_OUTCOME_LITTERING : ST_ENC_OUTCOME_JETTISONED));
            assert(!!(before.port_news&ST_PORT_NEWS_BIT(ST_PORT_LITTER))==(expected==-6));
            seen|=expected==-6 ? 1u : 2u;
            assert(before.police_score==expected && before.encounter.session.police_record==expected);
            assert(before.sell_price[ST_GOOD_WATER]==(expected==-6 ? (uint32_t)quote*90u/100u : quote));
            assert(before.galaxy.rng_state==rng && before.credits==1000u);
            assert(before.cargo[ST_GOOD_FURS]==13u && before.cost_basis[ST_GOOD_FURS]==1300u);
            memset((void *)ram,0,sizeof(ram));st_save_store_slots(ram,&before);
            assert(st_save_load_slots(&after,ram) && after.encounter.active);
            assert(after.port_news==before.port_news);
            assert(st_game_encounter_action(&after,ST_ENC_ACTION_SALVAGE)==ST_ENC_OUTCOME_SALVAGED);
            assert(after.cargo[ST_GOOD_WATER]==2u && st_game_hold(&after)==15u);
            assert(!after.encounter.active && !st_game_encounter_can_jettison(&after));
        }
        assert(seen==3u);
    }
}
static void test_boarding_resume(void){
    STEncounterSession *s;
    assert(st_game_new(&before,7654321u,2u));
    before.encounter.active=1u;
    before.encounter.kind=ST_ENC_TRADER;
    before.police_score=-7;
    s=&before.encounter.session;
    s->hostile=1u;
    s->opponent_fleeing=s->opponent_surrendered=1u;
    s->police_record=before.police_score;
    s->opponent.kind=ST_ENC_TRADER;
    s->opponent.ship.ship_type=ST_SHIP_GNAT;
    s->opponent.ship.max_hull=100u;
    s->opponent.ship.hull=30u;
    s->opponent.cargo[ST_GOOD_WATER]=2u;
    st_save_store_slots(ram,&before);
    assert(st_save_load_slots(&after,ram));
    assert(after.encounter.session.opponent_surrendered && st_game_encounter_boarding_yield(&after)==2u);
    assert(st_game_encounter_action(&after,ST_ENC_ACTION_BOARD)==ST_ENC_OUTCOME_BOARDED);
    assert(after.police_score==-9 && after.encounter.session.phase==ST_ENC_BOARDING);
    assert(st_game_encounter_plunder(&after,ST_GOOD_WATER,1u)==ST_ENC_OUTCOME_SALVAGED);
    st_save_store_slots(ram,&after);
    assert(st_save_load_slots(&before,ram));
    assert(before.encounter.active && before.encounter.session.phase==ST_ENC_BOARDING);
    assert(before.cargo[ST_GOOD_WATER]==1u && before.encounter.session.opponent.cargo[ST_GOOD_WATER]==1u);
    assert(st_game_encounter_action(&before,ST_ENC_ACTION_BOARD)==ST_ENC_OUTCOME_INVALID);
    assert(st_game_encounter_plunder(&before,ST_GOOD_WATER,1u)==ST_ENC_OUTCOME_SALVAGED);
    assert(st_game_encounter_action(&before,ST_ENC_ACTION_IGNORE)==ST_ENC_OUTCOME_ADVANCED);
    assert(!before.encounter.active && before.cargo[ST_GOOD_WATER]==2u);
    assert(before.police_score==-9 && before.credits==1000u);
    assert(st_game_encounter_action(&before,ST_ENC_ACTION_BOARD)==ST_ENC_OUTCOME_INVALID);
}
static void test_orbital_offer_resume(void){
    uint16_t price;
    assert(st_game_new(&before,71822u,2u));
    before.encounter.active=1u;
    before.encounter.kind=ST_ENC_TRADER;
    before.encounter.ticks_left=0u;
    before.encounter.session.opponent.kind=ST_ENC_TRADER;
    before.encounter.session.opponent.ship.ship_type=ST_SHIP_GNAT;
    before.encounter.session.opponent.cargo[ST_GOOD_WATER]=1u;
    before.buy_price[ST_GOOD_WATER]=40u;
    before.encounter.orbit_offer=st_game_choose_orbit_offer(&before,0u);
    assert(before.encounter.orbit_offer==ST_ENC_ACTION_BUY);
    price=st_game_encounter_quote(&before,ST_ENC_ACTION_BUY,ST_GOOD_WATER);
    assert(price);
    st_save_store_slots(ram,&before);
    assert(st_save_load_slots(&after,ram));
    assert(st_game_encounter_quote(&after,ST_ENC_ACTION_BUY,ST_GOOD_WATER)==price);
    assert(st_game_encounter_trade(&after,ST_ENC_ACTION_BUY,ST_GOOD_WATER)==ST_ENC_OUTCOME_TRADED);
    st_save_store_slots(ram,&after);
    assert(st_save_load_slots(&before,ram));
    assert(before.cargo[ST_GOOD_WATER]==1u && before.credits==1000u-price);
    assert(!before.encounter.active && st_game_encounter_trade_direction(&before)==ST_ENC_ACTION_IGNORE);
    assert(!st_game_encounter_quote(&before,ST_ENC_ACTION_BUY,ST_GOOD_WATER));
    assert(!st_game_encounter_quote(&before,ST_ENC_ACTION_SELL,ST_GOOD_WATER));
}
int main(void){
    uint32_t seq;
    assert(st_game_new(&before,71822u,2u));
    /* Simulate a partially resolved attack awaiting controller input. */
    before.encounter.active=1u;
    before.encounter.kind=ST_ENC_PIRATE;
    before.encounter.ticks_left=7u;before.encounter.arrival_pending=1u;
    before.encounter.session.phase=ST_ENC_ACTIVE;
    before.encounter.session.hostile=1u;
    before.encounter.session.difficulty=2u;
    before.encounter.session.opponent.kind=ST_ENC_PIRATE;
    before.encounter.session.opponent.ship.ship_type=ST_SHIP_GNAT;
    before.encounter.session.opponent.ship.hull=27u;
    before.encounter.session.opponent.ship.max_hull=100u;
    before.encounter.session.player.hull=before.hull-3u;
    before.encounter.session.player.shield[0]=-1;
    before.encounter.session.opponent.ship.shield[0]=-1;
    before.encounter.session.rounds=4u;
    before.hull=before.encounter.session.player.hull;
    st_save_store_slots(ram,&before);
    assert(st_save_slot_valid(ram,&seq) && seq==1u);
    assert(st_save_load_slots(&after,ram));
    assert(after.encounter.active && after.encounter.kind==ST_ENC_PIRATE);
    assert(after.encounter.ticks_left==7u && after.encounter.arrival_pending);
    assert(after.encounter.session.rounds==4u);
    assert(after.encounter.session.opponent.ship.hull==27u);
    assert(after.hull==before.hull);
    assert(after.encounter.session.player.hull==after.hull);
    assert(after.credits==before.credits);
    /* Store two copies, then tear newest one. Old copy remains usable. */
    before.encounter.session.opponent.ship.hull=13u;
    st_save_store_slots(ram,&before);
    assert(st_save_load_slots(&after,ram));
    assert(after.encounter.session.opponent.ship.hull==13u);
    ram[ST_SAVE_SLOT_BYTES+ST_SAVE_HEADER_BYTES+2u]^=0x1u;
    assert(st_save_load_slots(&after,ram));
    assert(after.encounter.session.opponent.ship.hull==27u);
    /* New encounter type uses the unchanged core layout. */
    assert(st_game_new(&before,71822u,2u));
    before.encounter.active=1u;
    before.encounter.kind=ST_ENC_MANTIS;
    before.encounter.session.hostile=1u;
    before.encounter.session.opponent.kind=ST_ENC_MANTIS;
    before.encounter.session.opponent.ship.ship_type=ST_SHIP_MANTIS;
    before.encounter.session.opponent.ship.hull=275u;
    st_save_store_slots(ram,&before);
    assert(st_save_load_slots(&after,ram));
    assert(after.encounter.kind==ST_ENC_MANTIS && after.encounter.session.hostile);
    assert(after.encounter.session.opponent.ship.hull==275u);
    test_salvage_resume();
    test_jettison_resume();
    test_boarding_resume();
    test_orbital_offer_resume();
    printf("PASS: combat, salvage, boarding and orbital offers persist in dual-slot SRAM\n");
    return 0;
}
