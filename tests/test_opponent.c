#include "opponent.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef struct {uint32_t state;uint32_t rolls;} Rng;
static uint16_t roll(void *ctx,uint16_t max){
    Rng *rng=(Rng*)ctx;
    uint32_t x=rng->state;
    x^=x<<13;x^=x>>17;x^=x<<5;
    rng->state=x;rng->rolls++;
    return max ? (uint16_t)((uint16_t)x%max) : 0u;
}
static void test_police_tiers(void){
    STOpponentParams p={0};
    p.kind=ST_ENC_POLICE;p.difficulty=2u;
    p.police_record=-30;assert(st_enc_ship_trials(&p)==1u);
    p.police_record=-31;assert(st_enc_ship_trials(&p)==3u);
    p.police_record=-70;assert(st_enc_ship_trials(&p)==3u);
    p.police_record=-71;assert(st_enc_ship_trials(&p)==5u);
    p.police_record=-300;assert(st_enc_ship_trials(&p)==5u);
    p.difficulty=4u;assert(st_enc_ship_trials(&p)==7u);
    p.difficulty=0u;assert(st_enc_ship_trials(&p)==3u);
    p.police_record=0;p.wild_aboard=1u;
    assert(st_enc_ship_trials(&p)==3u);
    p.difficulty=2u;assert(st_enc_ship_trials(&p)==5u);
}
static void test_gear_lotteries(void){
    uint8_t counts[ST_GADGETS],kind,k,item,i,n;
    for(kind=ST_OPP_WEAPON;kind<=ST_OPP_GADGET;kind++){
        memset(counts,0,sizeof(counts));
        n=kind==ST_OPP_WEAPON?ST_BUYABLE_WEAPONS:
          kind==ST_OPP_SHIELD?ST_BUYABLE_SHIELDS:ST_BUYABLE_GADGETS;
        for(k=0u;k<100u;k++){
            item=st_enc_gear_for_roll(kind,k);
            assert(item<n);
            ++counts[item];
        }
        for(i=0u;i<n;i++){
            uint8_t expected=kind==ST_OPP_WEAPON?st_weapons[i].chance:
                kind==ST_OPP_SHIELD?st_shields[i].chance:st_gadgets[i].chance;
            assert(counts[i]==expected && counts[i]>0u);
        }
        assert(st_enc_gear_for_roll(kind,100u)==255u);
    }
    assert(st_enc_gear_for_roll(255u,0u)==255u);
    assert(st_enc_gear_for_roll(ST_OPP_WEAPON,49u)==0u);
    assert(st_enc_gear_for_roll(ST_OPP_WEAPON,50u)==1u);
    assert(st_enc_gear_for_roll(ST_OPP_WEAPON,84u)==1u);
    assert(st_enc_gear_for_roll(ST_OPP_WEAPON,85u)==2u);
}
int main(void){
    uint8_t politics,difficulty,kind,i,j;
    uint32_t cases=0;
    STOpponent x,y;
    Rng r,r2;
    STOpponentParams p;
    test_police_tiers();
    test_gear_lotteries();
    memset(&p,0,sizeof(p));
    assert(!st_enc_generate_opponent(&x,&p,roll,&r));
    p.kind=ST_ENC_PIRATE;p.politics=0;
    assert(!st_enc_generate_opponent(0,&p,roll,&r));
    assert(!st_enc_generate_opponent(&x,0,roll,&r));
    p.difficulty=5;
    assert(!st_enc_generate_opponent(&x,&p,roll,&r));
    p.difficulty=2;p.politics=17;
    assert(!st_enc_generate_opponent(&x,&p,roll,&r));
    for(politics=0;politics<ST_POLITICS;politics++){
        for(difficulty=0;difficulty<5;difficulty++){
            for(kind=ST_ENC_PIRATE;kind<=ST_ENC_TRADER;kind++){
                p.kind=kind;p.difficulty=difficulty;p.politics=politics;
                p.player_worth=(uint32_t)(10000u+politics*100000u);
                p.police_record=(int16_t)(-10*(int16_t)politics);
                p.wild_aboard=0;
                r.state=0x4390de32UL + (uint32_t)(politics*41u+difficulty*7u+kind*3u);
                r.rolls=0u;r2=r;
                assert(st_enc_generate_opponent(&x,&p,roll,&r));
                assert(st_enc_generate_opponent(&y,&p,roll,&r2));
                assert(memcmp(&x,&y,sizeof(x))==0 && r.state==r2.state && r.rolls==r2.rolls);
                assert(r.rolls>0);
                assert(x.ship.ship_type<ST_BUYABLE_SHIPS);
                assert(x.ship.ship_size==st_shiptypes[x.ship.ship_type].size);
                assert(x.ship.max_hull==st_shiptypes[x.ship.ship_type].hull_strength);
                assert(x.ship.hull>0 && x.ship.hull<=x.ship.max_hull);
                assert(x.crew_count>0 && x.crew_count<=st_shiptypes[x.ship.ship_type].crew_quarters);
                assert(x.fuel==st_shiptypes[x.ship.ship_type].fuel_tanks);
                assert(x.ship.pilot>0 && x.ship.engineer>0 && x.ship.fighter>0);
                assert(x.ship.pilot<=16 && x.ship.engineer<=14 && x.ship.fighter<=14);
                assert(st_enc_opponent_bounty(&x)>=25 && st_enc_opponent_bounty(&x)<=2500);
                for(i=0;i<ST_SLOTS;i++){
                    assert(x.gadget[i]<0 || (uint8_t)x.gadget[i]<ST_BUYABLE_GADGETS);
                    assert(x.ship.weapon[i]<0 || (uint8_t)x.ship.weapon[i]<ST_BUYABLE_WEAPONS);
                    assert(x.ship.shield[i]<0 || (uint8_t)x.ship.shield[i]<ST_BUYABLE_SHIELDS);
                    if(x.ship.shield[i]>=0)
                        assert(x.ship.shield_strength[i]>0 &&
                               x.ship.shield_strength[i]<=st_shields[(uint8_t)x.ship.shield[i]].power);
                    else assert(x.ship.shield_strength[i]==0);
                    if(i>=st_shiptypes[x.ship.ship_type].weapon_slots)assert(x.ship.weapon[i]<0);
                    if(i>=st_shiptypes[x.ship.ship_type].shield_slots)assert(x.ship.shield[i]<0);
                    if(i>=st_shiptypes[x.ship.ship_type].gadget_slots)assert(x.gadget[i]<0);
                }
                for(j=0;j<ST_GOODS;j++){
                    assert(x.cargo[j]<=st_shiptypes[x.ship.ship_type].cargo_bays+15u);
                }
                cases++;
            }
        }
    }
    assert(cases==255UL);
    puts("PASS: 255 deterministic opponent generation cases across 17 governments, 5 levels and 3 factions");
    return 0;
}
