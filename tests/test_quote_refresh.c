/* Regression test for the stale market quotes bug (Codex PR #8 review).
 * A clean player's neutral trader attack sets record to -5; a dubious
 * player's attack drops -5 -> -7, which must refresh cached market quotes:
 * below -5 the criminal discount cuts
 * sell prices to 90%. The quotes are read immediately after the attack,
 * before any travel (travel recomputes quotes and would mask the bug).
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include "game.h"
#include "crew.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g;

/* Compare the word-sized premium and its wide fallback with the original
 * expression, including the minimum spread and all stored quote values. */
static void test_buy_quotes(void){
    uint32_t price;
    uint8_t skill;
    memset(&g,0,sizeof(g));
    for(skill=1u;skill<=12u;skill++){
        g.trader_skill=skill;
        for(price=1u;price<=UINT16_MAX;price++){
            uint32_t buy=price*(113u-skill)/100u;
            g.sell_price[0]=(uint16_t)price;
            g.buy_price[0]=1u;
            st_game_refresh_buy_quotes(&g);
            assert(g.buy_price[0]==(uint16_t)(buy>price?buy:price+1u));
        }
    }
}

static uint8_t pick_good(void){
    uint8_t i;
    for(i=0;i<ST_GOODS;i++)
        if(g.sell_price[i]>=10u)return i;
    return ST_GOODS;
}

static void attack_neutral_trader(int16_t expected){
    STEncounterSession *s;
    g.encounter.active=1u;
    g.encounter.kind=ST_ENC_TRADER;
    g.encounter.session.opponent.kind=ST_ENC_TRADER;
    g.encounter.session.opponent.ship.ship_type=ST_SHIP_GNAT;
    memset(g.encounter.session.opponent.gadget,-1,sizeof(g.encounter.session.opponent.gadget));
    g.encounter.session.hostile=0u;
    s=&g.encounter.session;
    s->police_record=g.police_score;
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
    /* Unarmed traders now flee before firing; whether they escape must
     * not affect the market quote refresh. */
    {uint8_t result=st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK);
     assert(result==ST_ENC_OUTCOME_STILL_FIGHTING || result==ST_ENC_OUTCOME_ADVANCED);}
    assert(g.police_score==expected);
}

int main(void){
    uint8_t good;
    uint16_t clean, discounted;
    uint32_t credits;
    test_buy_quotes();
    assert(st_game_new(&g,7654321u,2u));
    assert(g.police_score==0);
    good=pick_good();
    assert(good<ST_GOODS);
    clean=g.sell_price[good];
    /* Criminal discount: st_sell_price cuts the raw quote to 90%. */
    discounted=(uint16_t)((int32_t)clean*90/100);
    assert(discounted>0u && discounted<clean);
    attack_neutral_trader(-5);
    assert(g.sell_price[good]==clean);
    assert(st_game_new(&g,7654321u,2u));
    st_game_set_police_score(&g,-5);
    assert(g.sell_price[good]==clean);
    attack_neutral_trader(-7);
    assert(g.sell_price[good]==discounted);
    g.cargo[good]=1u;
    g.cost_basis[good]=clean;
    credits=g.credits;
    assert(st_game_sell(&g,good,1)==ST_TRADE_OK);
    assert(g.credits==credits+discounted);
    puts("PASS: attacking a neutral trader refreshes market quotes to the criminal discount");
    return 0;
}
