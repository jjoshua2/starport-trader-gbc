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
int main(void){
    Rng r={0x12098234UL};
    STEncounterSession s;
    STEncounterShip p=player();
    STOpponentParams params={ST_ENC_PIRATE,2,0,15000UL,0,0};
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
    /* Bounty gate uses the record before the kill. The kill still improves
     * both reputation and legal standing; criminals can earn eligibility. */
    for(i=0u;i<3u;i++){
        uint8_t slot;
        params.police_record=(int16_t)(-7+(int16_t)i);
        assert(st_enc_session_start(&s,&p,&params,roll,&r));
        s.opponent.ship.hull=1u;s.opponent.ship.engineer=1u;
        s.opponent.ship.weapon[0]=-1;
        for(slot=0u;slot<ST_SLOTS;slot++){
            s.opponent.ship.shield[slot]=-1;
            s.opponent.ship.shield_strength[slot]=0u;
        }
        st_enc_session_step(&s,ST_ENC_ACTION_ATTACK,&t,high,0);
        assert(t.phase==ST_ENC_WON && s.police_record==params.police_record+1);
        assert(s.reputation_gain>0);
        if(i<2u)assert(!t.reward_credits);
        else assert(t.reward_credits>=25u);
    }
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
    assert(t.phase==ST_ENC_WON && s.police_record==-9 && !t.reward_credits);
    /* Trader attacks make an otherwise clean player dubious then punish
     * aggression again. */
    params.kind=ST_ENC_TRADER;params.politics=1;p=player();
    assert(st_enc_session_start(&s,&p,&params,roll,&r));
    s.opponent.ship.hull=1;s.opponent.ship.engineer=1;
    s.opponent.ship.weapon[0]=-1;
    for(i=0;i<ST_SLOTS;i++){s.opponent.ship.shield[i]=-1;s.opponent.ship.shield_strength[i]=0;}
    st_enc_session_step(&s,ST_ENC_ACTION_ATTACK,&t,high,0);
    assert(t.phase==ST_ENC_WON && s.police_record==-11 && !t.reward_credits);
    /* A weaponless attack still provokes the target and takes return fire. */
    p=player();
    p.weapon[0]=-1;
    for(i=ST_ENC_POLICE;i<=ST_ENC_TRADER;i++){
        int16_t penalty=i==ST_ENC_POLICE ? -3 : -7;
        params.kind=i;
        assert(st_enc_session_start(&s,&p,&params,roll,&r));
        s.opponent.ship=player();
        st_enc_session_step(&s,ST_ENC_ACTION_ATTACK,&t,high,0);
        assert(t.accepted && s.hostile && s.provoked && s.rounds==1u);
        assert(s.police_record==penalty && t.player_hull_damage>0u);
        assert(s.player.hull<100u && s.opponent.ship.hull==100u && !t.enemy_hull_damage);
        st_enc_session_step(&s,ST_ENC_ACTION_ATTACK,&t,high,0);
        assert(t.accepted && s.rounds==2u && s.police_record==penalty);
        assert(t.player_hull_damage>0u && !t.enemy_hull_damage);
    }
    puts("PASS: pirate, police, trader combat; flee, attack, ignore, original bounty and reputation");
    return 0;
}
