/* Adapted from Pieter Spronck's Space Trader 1.2.2 Traveler.c,
 * Encounter.c and Skill.c. Copyright (C) 2000-2005 Pieter Spronck.
 * GPL-2.0-or-later. */
#ifdef __SDCC
#pragma bank 14
#endif
#include "rare_encounters.h"
#include "crew.h"
#include <string.h>
uint8_t st_rare_is_bottle(uint8_t kind) ST_GAME_BANKED {
    return kind==ST_ENC_BOTTLE_OLD || kind==ST_ENC_BOTTLE_GOOD;
}
static uint8_t bit(uint8_t kind){
    return kind==ST_ENC_BOTTLE_OLD?ST_RARE_OLD:ST_RARE_GOOD;
}
uint8_t st_rare_roll(STGame *g) ST_GAME_BANKED {
    uint8_t choice,kind;
    /* Original 5/1000 on empty route ticks after day 10. Four of the six
     * slots remain reserved for Marie Celeste and the three captains. */
    if(g->days<=10u || st_random(&g->galaxy,1000u)>=5u)return ST_ENC_NONE;
    choice=(uint8_t)st_random(&g->galaxy,6u);
    if(choice<4u)return ST_ENC_NONE;
    kind=choice==4u?ST_ENC_BOTTLE_OLD:ST_ENC_BOTTLE_GOOD;
    return g->rare_seen&bit(kind)?ST_ENC_NONE:kind;
}
void st_rare_bottle_start(STGame *g,uint8_t kind) ST_GAME_BANKED {
    STEncounterSession *s=&g->encounter.session;
    if(!st_rare_is_bottle(kind))return;
    /* Traveler.c generates a trader first, then changes the contact to
     * the bottle. Keep those RNG draws; never offer combat or trading. */
    g->rare_seen|=bit(kind);
    s->opponent.kind=kind;s->hostile=0u;s->opponent_fleeing=0u;
    s->opponent.ship.ship_type=ST_RARE_BOTTLE_SHIP;
    s->opponent.ship.ship_size=st_shiptypes[ST_RARE_BOTTLE_SHIP].size;
    s->opponent.ship.hull=s->opponent.ship.max_hull=10u;
}
uint8_t st_rare_valid(const STGame *g) ST_GAME_BANKED {
    uint8_t k=g->encounter.kind;
    if(g->rare_seen&~(ST_RARE_OLD|ST_RARE_GOOD))return 0u;
    if(g->encounter.active && st_rare_is_bottle(k))
        return g->days>10u && (g->rare_seen&bit(k)) &&
            g->encounter.session.opponent.kind==k &&
            g->encounter.session.opponent.ship.ship_type==ST_RARE_BOTTLE_SHIP &&
            !g->encounter.session.hostile && g->encounter.session.phase==ST_ENC_ACTIVE;
    return 1u;
}
static uint8_t capped(const uint8_t *s){
    return s[0]==10u && s[1]==10u && s[2]==10u && s[3]==10u;
}
static void increase(STGame *g,uint8_t *s){
    uint8_t i;
    if(capped(s))return;
    do{i=(uint8_t)st_random(&g->galaxy,4u);}while(s[i]>=10u);
    ++s[i];
}
static void decrease(STGame *g,uint8_t *s,uint8_t n){
    uint8_t i;
    /* Original does not decrease an entirely maxed commander. Guard
     * against an impossible selection rather than spinning forever. */
    if(capped(s) || (s[0]<=n && s[1]<=n && s[2]<=n && s[3]<=n))return;
    do{i=(uint8_t)st_random(&g->galaxy,4u);}while(s[i]<=n);
    s[i]-=n;
}
uint8_t st_rare_bottle_drink(STGame *g) ST_GAME_BANKED {
    uint8_t k=g->encounter.kind,s[4],before[4];
    if(!g->encounter.active || !st_rare_is_bottle(k) || !st_rare_valid(g))
        return ST_ENC_OUTCOME_INVALID;
    s[0]=g->commander_pilot;s[1]=g->commander_fighter;s[2]=g->commander_trader;s[3]=g->commander_engineer;
    if(k==ST_ENC_BOTTLE_GOOD){
        increase(g,s);if(g->difficulty<3u)increase(g,s);
    }else if(g->difficulty<3u){
        /* All-capped characters triggered an infinite loop in Palm's
         * original TonicTweakRandomSkill. They have nothing to change. */
        if(!capped(s)){
            memcpy(before,s,sizeof(s));
            do{increase(g,s);decrease(g,s,1u);}while(!memcmp(s,before,sizeof(s)));
        }
    }else{
        increase(g,s);increase(g,s);decrease(g,s,3u);
    }
    g->commander_pilot=s[0];g->commander_fighter=s[1];
    g->commander_trader=s[2];g->commander_engineer=s[3];
    st_crew_refresh(g);
    /* Retire the contact here, before the bridge advances the route. */
    g->encounter.session.phase=ST_ENC_IGNORED;
    return k==ST_ENC_BOTTLE_GOOD?ST_ENC_OUTCOME_TONIC_GOOD:ST_ENC_OUTCOME_TONIC_OLD;
}
