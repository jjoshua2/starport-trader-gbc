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
    p.kind=ST_ENC_TRADER;
    for(p.difficulty=0;p.difficulty<5u;p.difficulty++)assert(st_enc_ship_trials(&p)==1u);
}
/* Independent reference: the original Traveler.c ship selection loop. */
static uint8_t palm_ship_roll(uint8_t die){
    uint8_t i=0u;
    uint16_t sum=(uint16_t)st_shiptypes[0].occurrence;
    while(sum<die && i<ST_BUYABLE_SHIPS-1u){
        ++i;
        sum+=(uint16_t)st_shiptypes[i].occurrence;
    }
    return i;
}
static void test_catalog_weights(void){
    uint8_t category,die,i,limit,counts[ST_SHIPS],expected;
    for(category=ST_OPP_ROLL_SHIP;category<=ST_OPP_ROLL_GADGET;category++){
        memset(counts,0,sizeof(counts));
        limit=category==ST_OPP_ROLL_SHIP ? ST_BUYABLE_SHIPS :
              category==ST_OPP_ROLL_WEAPON ? ST_BUYABLE_WEAPONS :
              category==ST_OPP_ROLL_SHIELD ? ST_BUYABLE_SHIELDS : ST_BUYABLE_GADGETS;
        for(die=0u;die<100u;die++){
            i=st_enc_catalog_roll(category,die);
            assert(i<limit);
            if(category==ST_OPP_ROLL_SHIP)assert(i==palm_ship_roll(die));
            ++counts[i];
        }
        for(i=0u;i<limit;i++){
            expected=category==ST_OPP_ROLL_SHIP ? st_shiptypes[i].occurrence :
                     category==ST_OPP_ROLL_WEAPON ? st_weapons[i].chance :
                     category==ST_OPP_ROLL_SHIELD ? st_shields[i].chance : st_gadgets[i].chance;
            if(category==ST_OPP_ROLL_SHIP){
                if(i==0u)++expected;
                else if(i==limit-1u)--expected;
            }
            assert(counts[i]==expected);
        }
        assert(st_enc_catalog_roll(category,100u)==255u);
    }
    assert(st_enc_catalog_roll(ST_OPP_ROLL_SHIP,2u)==0u);
    assert(st_enc_catalog_roll(ST_OPP_ROLL_SHIP,98u)==ST_BUYABLE_SHIPS-2u);
    assert(st_enc_catalog_roll(ST_OPP_ROLL_SHIP,99u)==ST_BUYABLE_SHIPS-1u);
    assert(st_enc_catalog_roll(255u,0u)==255u);
}
static uint8_t gadget(const STOpponent *o,uint8_t id){
    uint8_t i;
    for(i=0u;i<ST_SLOTS;i++)if(o->gadget[i]==id)return 1u;
    return 0u;
}
static void test_roster_skills(void){
    STOpponent a,b;
    STOpponentParams p={0};
    uint8_t packed[29][2],d;
    uint16_t seed,crewed=0u;
    memset(packed,0xaa,sizeof(packed));
    p.kind=ST_ENC_PIRATE;p.politics=0u;p.player_worth=500000u;
    p.commander_skills[0]=p.commander_skills[1]=0xaau;
    p.zeethibal_skills[0]=p.zeethibal_skills[1]=0xaau;
    for(d=0u;d<5u;d++)for(seed=1u;seed<=50u;seed++){
        Rng x={123457u*seed,0u},y=x;
        uint8_t delta=d<=1u?11u:(d==4u?9u:10u);
        p.difficulty=d;p.mercenary_skills=0;p.jarek_bonus=0u;
        assert(st_enc_generate_opponent(&a,&p,roll,&x));
        p.mercenary_skills=packed;p.jarek_bonus=1u;
        assert(st_enc_generate_opponent(&b,&p,roll,&y));
        assert(x.state==y.state && x.rolls==y.rolls);
        assert(a.crew_count==b.crew_count);
        if(b.crew_count>1u){
            ++crewed;
            assert(b.ship.pilot==delta+3u*gadget(&b,ST_GADGET_NAVIGATING)+2u*gadget(&b,ST_GADGET_CLOAKING));
            assert(b.ship.fighter==delta+3u*gadget(&b,ST_GADGET_TARGETING));
            assert(b.ship.engineer==delta+3u*gadget(&b,ST_GADGET_AUTO_REPAIR));
            assert(b.trader==delta+1u);
            assert(st_enc_opponent_bounty(&b)>=st_enc_opponent_bounty(&a));
        }else{
            assert(a.ship.pilot==b.ship.pilot && a.ship.fighter==b.ship.fighter && a.ship.engineer==b.ship.engineer);
        }
    }
    assert(crewed>0u);
}
int main(void){
    uint8_t politics,difficulty,kind,i,j;
    uint32_t cases=0;
    STOpponent x,y;
    Rng r,r2;
    STOpponentParams p;
    test_police_tiers();
    test_catalog_weights();
    test_roster_skills();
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
