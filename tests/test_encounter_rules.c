/* Original Space Trader 1.2.2 deterministic combat/risk regression tests. */
#include "encounter_rules.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef struct {
    uint16_t values[8],maxima[8];
    uint8_t len,pos,wrong;
} StubRoll;
static uint16_t stub(void *context,uint16_t max){
    StubRoll *s=(StubRoll*)context;
    uint16_t v;
    if(s->pos>=s->len || !max){s->wrong=1;return 0;}
    v=s->values[s->pos];
    if(s->maxima[s->pos]!=max || v>=max)s->wrong=1;
    s->pos++;
    return v%max;
}
static STEncounterShip example(uint8_t type,uint8_t hull,uint8_t size){
    STEncounterShip x;uint8_t i;
    memset(&x,0,sizeof(x));
    x.ship_type=type;x.ship_size=size;x.hull=hull;x.max_hull=hull;
    x.fighter=5;x.pilot=5;x.engineer=1;
    for(i=0;i<3;i++){x.weapon[i]=-1;x.shield[i]=-1;}
    return x;
}
static STAttackRules context(uint8_t difficulty,uint8_t flee,uint8_t player){
    STAttackRules r={difficulty,flee,player,0,0};return r;
}
static void test_scoop(void){
    StubRoll rng;
    uint8_t d,a,b,j,good;
    uint16_t counts[10];
    for(d=0;d<=4;d++){
        memset(counts,0,sizeof(counts));
        if(d>=2)for(j=0;j<d;j++)if(j!=1){
            rng=(StubRoll){{j},{d},1,0,0};
            assert(st_enc_scoop_good(d,stub,&rng)==ST_ENC_NO_SCOOP);
            assert(!rng.wrong && rng.pos==rng.len);
        }
        for(a=0;a<10;a++)for(b=0;b<10;b++){
            rng=(StubRoll){{0},{0},0,0,0};
            if(d>=2){rng.values[rng.len]=1;rng.maxima[rng.len++]=d;}
            rng.values[rng.len]=a;rng.maxima[rng.len++]=10;
            if(a>=5){rng.values[rng.len]=b;rng.maxima[rng.len++]=10;}
            good=st_enc_scoop_good(d,stub,&rng);
            assert(good==(a<5?a:b) && !rng.wrong && rng.pos==rng.len);
            counts[good]++;
        }
        for(j=0;j<10;j++)assert(counts[j]==(j<5?15:5));
    }
}
int main(void){
    STEncounterShip a,b;STAttackResult out;
    StubRoll rng;uint8_t d,i;
    uint32_t n=0;
    const int8_t guns[3]={0,1,3},empty[3]={-1,3,0},hole[3]={1,-1,3};
    test_scoop();
    assert(st_enc_total_weapons(guns,-1,-1)==125);
    assert(st_enc_total_weapons(guns,0,0)==15);
    assert(st_enc_total_weapons(guns,3,3)==85);
    assert(st_enc_total_weapons(empty,-1,-1)==0);
    assert(st_enc_total_weapons(hole,-1,-1)==25);
    for(d=0;d<5;d++){
        uint8_t pirates=0,police=0,traders=0,none=0;
        for(i=0;i<44u-2u*d;i++){
            uint8_t kind=st_enc_roll_kind(i,d,0,0,3,4,5,0);
            if(kind==ST_ENC_PIRATE)pirates++;
            else if(kind==ST_ENC_POLICE)police++;
            else if(kind==ST_ENC_TRADER)traders++;
            else none++;
            n++;
        }
        assert(pirates==3 && police==4 && traders==5);
        assert((uint16_t)pirates+police+traders+none==(uint16_t)(44u-2u*d));
    }
    /* Skip pirates after a raid while leaving the patrol/trader thresholds intact. */
    assert(st_enc_roll_kind(0,2,0,1,3,4,5,0)==ST_ENC_POLICE);
    assert(st_enc_roll_kind(3,2,0,1,3,4,5,0)==ST_ENC_POLICE);
    assert(st_enc_roll_kind(7,2,0,1,3,4,5,0)==ST_ENC_TRADER);
    assert(st_enc_roll_kind(12,2,0,1,3,4,5,0)==ST_ENC_NONE);
    assert(st_enc_roll_kind(3,2,0,0,3,4,5,-31)==ST_ENC_POLICE);
    assert(st_enc_roll_kind(12,2,0,0,3,4,5,-71)==ST_ENC_POLICE);
    assert(st_enc_roll_kind(2,2,1,0,3,4,5,0)==ST_ENC_POLICE);
    assert(st_enc_roll_kind(40,2,0,0,3,4,5,0)==ST_ENC_NONE);
    assert(st_enc_player_escapes(0,1,10,0,0));
    assert(st_enc_player_escapes(2,5,5,4,1));
    assert(!st_enc_player_escapes(4,1,10,0,9));
    assert(st_enc_opponent_escapes(5,5,0,2));
    assert(!st_enc_opponent_escapes(5,5,4,0));
    assert(st_enc_bounty(0)==25);
    assert(st_enc_bounty(5000)==25);
    assert(st_enc_bounty(123456)==600);
    assert(st_enc_bounty(10000000UL)==2500);
    a=example(1,100,1);b=example(1,100,1);
    a.weapon[0]=1;
    rng=(StubRoll){{0},{0},0,0,0};
    out=st_enc_attack(&a,&b,context(0,1,1),stub,&rng);
    assert(out.hit==0 && rng.pos==0 && b.hull==100);
    /* Fighter draw 0 vs pilot draw 1: a miss. */
    rng=(StubRoll){{0,1},{6,7},2,0,0};
    out=st_enc_attack(&a,&b,context(2,0,0),stub,&rng);
    assert(!out.hit && rng.pos==2 && !rng.wrong);
    /* Hit: beam (25), engineer 1 => damage max 25, roll 20.
     * First shield absorbs 14, rest hits hull minus 0 engineer reduction;
     * opponent hull cap 100/2 does not apply at this damage level.
     */
    b.shield[0]=0;b.shield_strength[0]=14;
    rng=(StubRoll){{1,0,20,0},{6,7,25,1},4,0,0};
    out=st_enc_attack(&a,&b,context(2,0,0),stub,&rng);
    assert(!rng.wrong && rng.pos==4);
    assert(out.hit && out.shield_damage==14 && out.hull_damage==6);
    assert(b.shield_strength[0]==0 && b.hull==94);
    /* Defensive shield entirely consumes a hit: engineer roll is skipped. */
    b=example(1,100,1);b.shield[0]=0;b.shield_strength[0]=50;
    rng=(StubRoll){{1,0,24},{6,7,25},3,0,0};
    out=st_enc_attack(&a,&b,context(2,0,0),stub,&rng);
    assert(out.hit && out.hull_damage==0 && out.shield_damage==24 && b.hull==100 && !rng.wrong);
    /* Scarab is only vulnerable to pulse and Morgan laser in original game. */
    b=example(ST_ENC_SCARAB_TYPE,100,3);
    rng=(StubRoll){{1,0},{8,7},2,0,0};
    out=st_enc_attack(&a,&b,context(2,0,0),stub,&rng);
    assert(!out.hit && b.hull==100 && !rng.wrong);
    a.weapon[0]=0; /* pulse against Scarab */
    rng=(StubRoll){{1,0,12,0},{8,7,15,1},4,0,0};
    out=st_enc_attack(&a,&b,context(2,0,0),stub,&rng);
    assert(out.hit && out.hull_damage==12 && b.hull==88 && !rng.wrong);
    /* Original per-hit damage cap, including difficulty adjustments. */
    a.weapon[0]=3;a.weapon[1]=3;a.weapon[2]=3;
    for(d=0;d<5;d++){
        uint16_t maxd;
        b=example(1,100,1);b.engineer=1;
        rng=(StubRoll){{1,0,200,0},{6,7,260,1},4,0,0};
        out=st_enc_attack(&a,&b,context(d,0,1),stub,&rng);
        maxd=100u/(d<4u?4u-d:1u);
        assert(out.hull_damage==maxd && b.hull==100-maxd && !rng.wrong);
        ++n;
    }
    /* Reactor bonus: on Normal multiplies damage by 1.99. */
    a.weapon[0]=1;a.weapon[1]=-1;
    b=example(1,100,1);
    rng=(StubRoll){{1,0,20,0},{6,7,25,1},4,0,0};
    { STAttackRules ctx=context(2,0,1);ctx.player_reactor_active=1;
      out=st_enc_attack(&a,&b,ctx,stub,&rng); }
    assert(!rng.wrong && out.hull_damage==39);
    printf("PASS: %lu encounter-category combinations plus combat rolls, shields, flee, bounty, Scarab and difficulty caps\n",(unsigned long)n);
    return 0;
}
