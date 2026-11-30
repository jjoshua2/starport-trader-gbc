/* Independent live encounter session tests with deterministic RNG.
 * GPL-2.0-or-later, original formulas used by encounter_rules.c.
 */
#include "encounter_session.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct {uint32_t x;} Rng;
static uint16_t roll(void *ctx,uint16_t n){
    Rng *r=(Rng*)ctx;
    uint32_t v=r->x;v^=v<<13;v^=v>>17;v^=v<<5;r->x=v;
    return n ? (uint16_t)((uint16_t)v%n):0;
}
static uint16_t high(void *ctx,uint16_t n){(void)ctx;return n?(uint16_t)(n-1u):0;}
static STEncounterShip player(void){
    STEncounterShip p;uint8_t i;
    memset(&p,0,sizeof(p));p.ship_type=ST_SHIP_GNAT;p.ship_size=1;
    p.hull=100;p.max_hull=100;p.pilot=8;p.fighter=8;p.engineer=5;
    for(i=0;i<ST_SLOTS;i++){p.weapon[i]=-1;p.shield[i]=-1;}
    p.weapon[0]=0;
    return p;
}
static uint16_t fixed_roll(void *ctx,uint16_t n){
    uint16_t v=*(uint16_t*)ctx;
    assert(v<n);
    return v;
}
static void test_patrol(void){
    STEncounterSession s;
    uint8_t inspected=0u,i;
    uint16_t value=0u;
    memset(&s,0,sizeof(s));
    s.player=player();s.opponent.ship=player();s.opponent.kind=ST_ENC_POLICE;
    for(i=0;i<ST_SLOTS;i++)s.opponent.gadget[i]=-1;
    s.difficulty=2u;
    s.police_record=-5;
    assert(st_enc_session_patrol(&s,0,0,&inspected,fixed_roll,&value));
    assert(inspected && !s.police_pass && !s.hostile);
    assert(st_enc_session_patrol(&s,0,0,&inspected,fixed_roll,&value));
    assert(s.police_pass && !s.hostile);
    inspected=0u;s.police_record=0;value=1u;
    assert(st_enc_session_patrol(&s,0,0,&inspected,fixed_roll,&value));
    assert(s.police_pass && !inspected);
    value=0u;
    assert(st_enc_session_patrol(&s,0,0,&inspected,fixed_roll,&value));
    assert(!s.police_pass && inspected);
    inspected=0u;s.police_record=5;
    assert(st_enc_session_patrol(&s,0,0,&inspected,fixed_roll,&value));
    assert(s.police_pass && !inspected);
    value=1u;
    assert(st_enc_session_patrol(&s,0,0,&inspected,fixed_roll,&value));
    assert(!s.police_pass && inspected);
    s.police_record=-6;value=0u;
    assert(st_enc_session_patrol(&s,39u,0,&inspected,fixed_roll,&value) && s.hostile);
    assert(st_enc_session_patrol(&s,40u,0,&inspected,fixed_roll,&value) && s.opponent_fleeing && !s.hostile);
    s.opponent.ship.ship_type=(uint8_t)(s.player.ship_type+1u);
    assert(st_enc_session_patrol(&s,40u,0,&inspected,fixed_roll,&value) && s.hostile);
    s.player.engineer=6u;
    assert(st_enc_session_patrol(&s,0,1,&inspected,fixed_roll,&value) && s.police_pass && !s.hostile);
    s.opponent.gadget[0]=ST_GADGET_CLOAKING;s.opponent.ship.engineer=7u;
    assert(!st_enc_session_patrol(&s,40u,0,&inspected,fixed_roll,&value));
    s.police_record=0;inspected=0u;value=1u;
    assert(!st_enc_session_patrol(&s,0,0,&inspected,fixed_roll,&value));
    value=0u;
    assert(st_enc_session_patrol(&s,0,0,&inspected,fixed_roll,&value) && inspected);
}
static void test_opening_tactics(void){
    STEncounterSession s;
    uint16_t value=100u;
    uint8_t i;
    memset(&s,0,sizeof(s));
    s.player=player();s.opponent.ship=player();s.opponent.kind=ST_ENC_PIRATE;
    for(i=0u;i<ST_SLOTS;i++)s.opponent.gadget[i]=-1;
    assert(st_enc_session_civilian(&s,0u,0u,fixed_roll,&value) && s.hostile);
    assert(st_enc_session_civilian(&s,1000u,0u,fixed_roll,&value) && s.opponent_fleeing && !s.hostile);
    s.opponent.ship.ship_type=s.player.ship_type+1u;
    assert(st_enc_session_civilian(&s,1000u,0u,fixed_roll,&value) && s.hostile);
    s.opponent.ship.ship_type=7u;s.player.ship_type=9u;
    assert(st_enc_session_civilian(&s,1000u,0u,fixed_roll,&value) && s.hostile);
    s.player.engineer=6u;
    assert(st_enc_session_civilian(&s,0u,1u,fixed_roll,&value) && !s.hostile && !s.opponent_fleeing);
    s.opponent.kind=ST_ENC_MANTIS;
    assert(st_enc_session_civilian(&s,1000u,1u,fixed_roll,&value) && s.hostile);
    s.opponent.kind=ST_ENC_TRADER;s.opponent.ship.ship_type=1u;
    s.police_record=-9;
    assert(st_enc_session_civilian(&s,1000u,0u,fixed_roll,&value) && !s.opponent_fleeing);
    s.police_record=-10;
    assert(st_enc_session_civilian(&s,1000u,0u,fixed_roll,&value) && s.opponent_fleeing);
    s.opponent.gadget[0]=ST_GADGET_CLOAKING;s.opponent.ship.engineer=7u;
    assert(!st_enc_session_civilian(&s,1000u,0u,fixed_roll,&value));
    s.opponent.kind=ST_ENC_PIRATE;
    assert(!st_enc_session_civilian(&s,1000u,0u,fixed_roll,&value));
    assert(st_enc_session_civilian(&s,0u,0u,fixed_roll,&value) && s.hostile);
}
static void test_combat_reactions(void){
    STEncounterSession s;
    uint16_t value=9u;
    memset(&s,0,sizeof(s));
    s.player=player();s.opponent.ship=player();s.hostile=1u;
    s.opponent.kind=ST_ENC_POLICE;s.opponent.ship.hull=49u;
    st_enc_session_react(&s,100u,100u,fixed_roll,&value);
    assert(s.opponent_fleeing && !s.opponent_surrendered);
    s.opponent_fleeing=0u;s.player.hull=49u;value=5u;
    st_enc_session_react(&s,100u,100u,fixed_roll,&value);
    assert(!s.opponent_fleeing);
    value=6u;st_enc_session_react(&s,100u,100u,fixed_roll,&value);
    assert(s.opponent_fleeing);
    s.opponent.kind=ST_ENC_PIRATE;s.player.hull=100u;
    s.opponent.ship.hull=65u;s.opponent_fleeing=0u;value=9u;
    st_enc_session_react(&s,100u,100u,fixed_roll,&value);
    assert(s.opponent_fleeing && s.opponent_surrendered);
    s.opponent_surrendered=s.opponent_fleeing=0u;value=8u;
    st_enc_session_react(&s,100u,100u,fixed_roll,&value);
    assert(s.opponent_fleeing && !s.opponent_surrendered);
    s.opponent.kind=ST_ENC_TRADER;s.opponent_fleeing=0u;value=4u;
    st_enc_session_react(&s,100u,100u,fixed_roll,&value);
    assert(s.opponent_surrendered);
    s.opponent_fleeing=s.opponent_surrendered=0u;value=3u;
    st_enc_session_react(&s,100u,100u,fixed_roll,&value);
    assert(s.opponent_fleeing && !s.opponent_surrendered);
    s.opponent_fleeing=0u;s.opponent.ship.hull=89u;s.player.hull=65u;value=7u;
    st_enc_session_react(&s,100u,100u,fixed_roll,&value);
    assert(!s.opponent_fleeing);
    value=8u;st_enc_session_react(&s,100u,100u,fixed_roll,&value);
    assert(s.opponent_fleeing && !s.opponent_surrendered);
    s.opponent.kind=ST_ENC_MANTIS;s.opponent_fleeing=0u;s.opponent.ship.hull=1u;
    st_enc_session_react(&s,100u,100u,fixed_roll,&value);
    assert(!s.opponent_fleeing);
}
int main(void){
    test_combat_reactions();
    test_patrol();
    test_opening_tactics();
    Rng r={0x12098234UL};
    STEncounterSession s;
    STEncounterShip p=player();
    STOpponentParams params={.kind=ST_ENC_PIRATE,.difficulty=2,.politics=0,.player_worth=15000UL};
    STEncounterTurn t;
    uint8_t i;
    assert(!st_enc_session_start(0,&p,&params,roll,&r));
    assert(st_enc_session_start(&s,&p,&params,roll,&r));
    assert(s.difficulty==2 && s.hostile && s.phase==ST_ENC_ACTIVE);
    assert(s.opponent.kind==ST_ENC_PIRATE);
    assert((st_enc_session_step(&s,ST_ENC_ACTION_IGNORE,&t,roll,&r), !t.accepted));
    assert(s.phase==ST_ENC_ACTIVE);
    /* On Beginner, fleeing is guaranteed and the opponent's volley is skipped. */
    params.difficulty=0;p=player();
    assert(st_enc_session_start(&s,&p,&params,roll,&r));
    st_enc_session_step(&s,ST_ENC_ACTION_FLEE,&t,roll,&r);
    assert(t.accepted && t.phase==ST_ENC_ESCAPED && s.player.hull==100);
    assert((st_enc_session_step(&s,ST_ENC_ACTION_ATTACK,&t,roll,&r), !t.accepted));
    /* Original fight order: hostile enemy attacks before player; a guaranteed
     * surviving player with enough lasers can destroy a 1-HP pirate.
     */
    params.difficulty=2;p=player();p.fighter=15;p.engineer=10;p.weapon[1]=1;
    assert(st_enc_session_start(&s,&p,&params,roll,&r));
    s.opponent.ship.hull=1;s.opponent.ship.engineer=1;
    s.opponent.ship.weapon[0]=-1;
    for(i=0;i<ST_SLOTS;i++){s.opponent.ship.shield[i]=-1;s.opponent.ship.shield_strength[i]=0;}
    st_enc_session_step(&s,ST_ENC_ACTION_ATTACK,&t,high,0);
    assert(t.accepted && t.phase==ST_ENC_WON);
    assert(t.reward_credits>=25 && t.reward_credits<=2500);
    assert(s.police_record==1);
    assert(s.reputation_gain==1+(s.opponent.ship.ship_type>>1));
    assert((st_enc_session_step(&s,ST_ENC_ACTION_ATTACK,&t,high,0), !t.accepted));
    /* Criminals do not receive the bounty advertised only to lawful pilots.
     * The boundary is evaluated before the kill improves the record. */
    params.police_record=-6;
    assert(st_enc_session_start(&s,&p,&params,roll,&r));
    s.opponent.ship.hull=1;s.opponent.ship.engineer=1;
    s.opponent.ship.weapon[0]=-1;
    for(i=0;i<ST_SLOTS;i++){s.opponent.ship.shield[i]=-1;s.opponent.ship.shield_strength[i]=0;}
    st_enc_session_step(&s,ST_ENC_ACTION_ATTACK,&t,high,0);
    assert(t.phase==ST_ENC_WON && !t.reward_credits && s.police_record==-5);
    params.police_record=-5;
    assert(st_enc_session_start(&s,&p,&params,roll,&r));
    s.opponent.ship.hull=1;s.opponent.ship.engineer=1;
    s.opponent.ship.weapon[0]=-1;
    for(i=0;i<ST_SLOTS;i++){s.opponent.ship.shield[i]=-1;s.opponent.ship.shield_strength[i]=0;}
    st_enc_session_step(&s,ST_ENC_ACTION_ATTACK,&t,high,0);
    assert(t.phase==ST_ENC_WON && t.reward_credits>=25u && s.police_record==-4);
    params.police_record=0;
    /* Police encounter: ignoring is permissible; attacking has original
     * -3 record cost and kill has additional -6.
     */
    params.kind=ST_ENC_POLICE;params.politics=2;p=player();
    assert(st_enc_session_start(&s,&p,&params,roll,&r));
    assert(!s.hostile);
    st_enc_session_step(&s,ST_ENC_ACTION_IGNORE,&t,roll,&r);
    assert(t.accepted && t.phase==ST_ENC_IGNORED);
    assert(s.police_record==0 && !t.reward_credits);
    assert(st_enc_session_start(&s,&p,&params,roll,&r));
    s.opponent.ship.hull=1;s.opponent.ship.engineer=1;
    s.opponent.ship.weapon[0]=-1;
    for(i=0;i<ST_SLOTS;i++){s.opponent.ship.shield[i]=-1;s.opponent.ship.shield_strength[i]=0;}
    st_enc_session_step(&s,ST_ENC_ACTION_ATTACK,&t,high,0);
    assert(t.phase==ST_ENC_WON && s.police_record==-19 && !t.reward_credits);
    /* A neutral trader attack makes a clean player dubious; the kill
     * imposes the distinct -4 penalty. */
    params.kind=ST_ENC_TRADER;params.politics=1;p=player();
    assert(st_enc_session_start(&s,&p,&params,roll,&r));
    s.opponent.ship.hull=1;s.opponent.ship.engineer=1;
    s.opponent.ship.weapon[0]=-1;
    for(i=0;i<ST_SLOTS;i++){s.opponent.ship.shield[i]=-1;s.opponent.ship.shield_strength[i]=0;}
    st_enc_session_step(&s,ST_ENC_ACTION_ATTACK,&t,high,0);
    assert(t.phase==ST_ENC_WON && s.police_record==-9 && !t.reward_credits);
    /* Palm Encounter.c refuses unarmed attacks before any RNG or penalty. */
    p=player();p.weapon[0]=-1;
    for(i=ST_ENC_PIRATE;i<=ST_ENC_TRADER;i++){
        STEncounterSession before;uint32_t rng;
        params.kind=i;
        assert(st_enc_session_start(&s,&p,&params,roll,&r));
        s.opponent.ship=player();before=s;rng=r.x;
        st_enc_session_step(&s,ST_ENC_ACTION_ATTACK,&t,roll,&r);
        assert(!t.accepted && !memcmp(&s,&before,sizeof(s)) && r.x==rng);
    }
    /* A surrender still allows an escape roll, but the shot itself has
     * normal defense odds. high() rolls 8 vs 8: hit normally, miss fleeing. */
    p=player();params.kind=ST_ENC_PIRATE;
    assert(st_enc_session_start(&s,&p,&params,roll,&r));
    s.opponent.ship=player();s.opponent_fleeing=1u;s.opponent_surrendered=1u;
    {STEncounterSession fleeing=s;
     fleeing.opponent_surrendered=0u;
     st_enc_session_step(&s,ST_ENC_ACTION_ATTACK,&t,high,0);
     assert(t.accepted && t.enemy_hull_damage>0u);
     st_enc_session_step(&fleeing,ST_ENC_ACTION_ATTACK,&t,high,0);
     assert(t.accepted && !t.enemy_hull_damage);
    }
    /* Attack a dubious neutral trader, or a trader already fleeing.
     * Only a neutral provocation costs record; neither can underflow. */
    params.kind=ST_ENC_TRADER;params.police_record=-5;
    assert(st_enc_session_start(&s,&p,&params,roll,&r));
    st_enc_session_note_attack(&s);assert(s.police_record==-7);
    st_enc_session_note_attack(&s);assert(s.police_record==-7);
    assert(st_enc_session_start(&s,&p,&params,roll,&r));
    s.opponent_fleeing=1u;st_enc_session_note_attack(&s);assert(s.police_record==-5);
    s.hostile=0u;s.opponent_fleeing=0u;s.police_record=INT16_MIN;
    st_enc_session_note_attack(&s);assert(s.police_record==INT16_MIN);
    s.opponent.kind=ST_ENC_POLICE;st_enc_session_note_attack(&s);
    assert(s.police_record==INT16_MIN);
    puts("PASS: pirate, police, trader combat; flee, attack, ignore, original bounty and reputation");
    return 0;
}
