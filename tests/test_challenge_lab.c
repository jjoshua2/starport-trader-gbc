/* Regression tests for host-only challenge knobs, not cartridge behavior. */
#include "challenge_lab.h"
#include "game.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint16_t roll(void *ctx,uint16_t max){
    uint32_t *state=ctx,x=*state;
    x^=x<<13;x^=x>>17;x^=x<<5;*state=x;
    return max?(uint16_t)(x%max):0u;
}
int main(void){
    static STGame g;
    static const char *const names[]={"fleet-only","veteran","elite","impossible-plus"};
    STOpponentParams p={0};
    STOpponent a,b;
    uint8_t counts[ST_BUYABLE_SHIPS]={0},die,i,k,d;
    uint32_t x,y,seed;
    for(die=0;die<100u;die++)++counts[st_lab_ship_roll(die)];
    for(i=0;i<ST_BUYABLE_SHIPS;i++)assert(counts[i]==st_shiptypes[i].occurrence);
    assert(st_lab_ship_roll(100u)==255u);
    assert(st_enc_catalog_roll(ST_OPP_ROLL_SHIP,2u)==0u);
    assert(st_lab_ship_roll(2u)==1u);
    assert(st_enc_catalog_roll(ST_OPP_ROLL_SHIP,98u)==8u);
    assert(st_lab_ship_roll(98u)==9u);
    assert(!st_lab_select("unknown"));
    for(k=0;k<sizeof(names)/sizeof(names[0]);k++){
        assert(st_lab_select(names[k]));d=st_lab_profile->base_difficulty;
        p.difficulty=d;p.kind=ST_ENC_PIRATE;p.player_worth=400000u;
        assert(st_lab_applies(&p));
        assert(st_enc_ship_trials(&p)==5u+d-2u+st_lab_profile->ship_trials);
        p.kind=ST_ENC_POLICE;p.police_record=-71;
        assert(st_enc_ship_trials(&p)==5u+d-2u+st_lab_profile->ship_trials);
        p.kind=ST_ENC_TRADER;assert(!st_lab_applies(&p));
        for(i=0;i<ST_POLITICS;i++)for(seed=1u;seed<=8u;seed++){
            p.politics=i;p.kind=ST_ENC_TRADER;
            assert(st_lab_select("classic"));
            x=y=seed*123457u;
            assert(st_enc_generate_opponent(&a,&p,roll,&x));
            assert(st_lab_select(names[k]));
            assert(st_enc_generate_opponent(&b,&p,roll,&y));
            assert(x==y && !memcmp(&a,&b,sizeof(a)));
            p.kind=ST_ENC_PIRATE;x=y=seed*123457u;
            assert(st_enc_generate_opponent(&a,&p,roll,&x));
            assert(st_enc_generate_opponent(&b,&p,roll,&y));
            assert(x==y && !memcmp(&a,&b,sizeof(a)));
            assert(a.ship.ship_type<ST_BUYABLE_SHIPS && a.crew_count<=st_shiptypes[a.ship.ship_type].crew_quarters);
        }
    }
    assert(st_lab_select("classic"));
    st_lab_skill_budget=20u;
    assert(st_game_new_commander(&g,93000u,3u,10u,1u,5u,4u));
    assert(!st_game_new_commander(&g,93000u,3u,10u,1u,10u,4u));
    st_lab_skill_budget=25u;
    assert(!st_game_new_commander(&g,93000u,3u,10u,1u,5u,4u));
    assert(st_game_new_commander(&g,93000u,3u,10u,1u,10u,4u));
    assert(g.credits==1000u && g.ship_type==ST_SHIP_GNAT && g.weapon[0]==0);
    {uint8_t seen=0u,m;static STGame control;
     st_lab_skill_budget=20u;
     assert(st_lab_select("hard-plus"));
     for(seed=0u;seed<256u;seed++){
         st_lab_begin(seed);m=st_lab_scenario();
         assert(m && !(m&(m-1u)) && st_lab_mode()==ST_LAB_HARD_PLUS);
         seen|=m;st_lab_begin(seed);assert(st_lab_scenario()==m);
     }
     assert(seen==ST_SCENARIO_CORE);
     assert(st_lab_select("classic"));
     assert(st_game_new_commander(&control,93000u,3u,10u,1u,5u,4u));
     assert(st_lab_select("trade-war"));st_lab_begin(93000u);
     assert(st_game_new_commander(&g,93000u,3u,10u,1u,5u,4u));
     assert(!memcmp(&g.galaxy,&control.galaxy,sizeof(g.galaxy)));
     assert(!memcmp(g.sell_price,control.sell_price,sizeof(g.sell_price)));
     for(i=0u;i<ST_GOODS;i++)assert(g.buy_price[i]>=control.buy_price[i]);
     assert(st_lab_custom(3u,ST_LAB_SCARCE|ST_LAB_HIGH_STAKES|ST_LAB_POLICE_STATE|ST_LAB_FRONTIER));
     st_lab_begin(1u);
     assert(st_lab_cost(20u)==25u && st_lab_cost(2u)==3u);
     assert(st_lab_patrol_range(40u)==20u && st_lab_pirates(0u)==0u && st_lab_pirates(4u)==6u);
     assert(st_lab_recovery_fee()==1500u && st_lab_mode()==ST_LAB_DIAGNOSTIC);
     assert(!st_lab_custom(2u,1u) && !st_lab_custom(3u,64u));
     assert(st_lab_scenario_select(1u,ST_SCENARIO_POLICE,ST_LAB_CUSTOM));
     assert(st_lab_pirates(6u)==3u && st_lab_police(3u)==5u && st_lab_police(0u)==0u);
     assert(st_lab_scenario_select(2u,ST_SCENARIO_EMBARGO,ST_LAB_CUSTOM));
     assert(!st_lab_export_allowed(0u,ST_GOOD_ROBOTS) && st_lab_export_allowed(0u,ST_GOOD_MACHINES));
     assert(!st_lab_export_allowed(100u,ST_GOOD_MACHINES) && st_lab_export_allowed(100u,ST_GOOD_ROBOTS));
     assert(st_lab_export_allowed(100u,ST_GOOD_MEDICINE));
     assert(st_lab_scenario_select(0u,ST_SCENARIO_NETWORK,ST_LAB_CUSTOM));
     assert(st_is_wormhole_route(&g.galaxy,g.galaxy.wormholes[1],g.galaxy.wormholes[0]));
     assert(!st_lab_scenario_select(3u,ST_SCENARIO_NETWORK,ST_LAB_HARD_PLUS));
    }
    puts("PASS: classic isolation, exact ship weights, six distinct modifiers, random Hard+, custom masks and skill budgets");
    return 0;
}
