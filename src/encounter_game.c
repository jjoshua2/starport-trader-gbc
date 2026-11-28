/* Persistent in-game encounter bridge, copyright (C) 2026 contributors.
 * Pieter Spronck, Space Trader 1.2.2 original encounter mechanics;
 * GPL-2.0-or-later. Uses source-derived opponent.c + encounter_session.c
 * rather than inventing a duplicate opponent generator.
 *
 * ALPHA departures: original special/quest encounters, police inspections,
 * surrender, plunder, ongoing repair and orbital trade not implemented.
 */
#include "game.h"
#include <string.h>
#ifdef __SDCC
#define ST_ENC_CALLBACK_HOME __nonbanked
#else
#define ST_ENC_CALLBACK_HOME
#endif
static uint16_t groll(void *ctx,uint16_t max) ST_ENC_CALLBACK_HOME {
    STGame *g=(STGame *)ctx;
    return st_random(&g->galaxy,max);
}
static uint32_t worth(const STGame *g){
    int32_t price=st_game_ship_tradein(g);
    uint32_t ship=price>0?(uint32_t)price:0u;
    return ship>ST_MAX_CREDITS-g->credits?ST_MAX_CREDITS:ship+g->credits;
}
static STEncounterShip player_ship(const STGame *g){
    STEncounterShip p;
    uint8_t i;
    memset(&p,0,sizeof(p));
    p.ship_type=g->ship_type;
    p.ship_size=st_shiptypes[g->ship_type].size;
    p.max_hull=st_shiptypes[g->ship_type].hull_strength;
    p.hull=g->hull;
    p.fighter=st_game_effective_skill(g,ST_SKILL_FIGHTER);
    p.pilot=st_game_effective_skill(g,ST_SKILL_PILOT);
    p.engineer=st_game_effective_skill(g,ST_SKILL_ENGINEER);
    for(i=0;i<ST_SLOTS;i++){
        p.weapon[i]=g->weapon[i];
        p.shield[i]=g->shield[i];
        p.shield_strength[i]=g->shield_strength[i];
    }
    return p;
}
static void sync_player(STGame *g){
    uint8_t i;
    STEncounterSession *s=&g->encounter.session;
    g->hull=s->player.hull;
    for(i=0;i<ST_SLOTS;i++)
        g->shield_strength[i]=s->player.shield_strength[i];
    g->police_score=s->police_record;
}
uint8_t st_game_encounter_next(STGame *g){
    STEncounterState *e=&g->encounter;
    const STPolitics *p;
    STOpponentParams params;
    STEncounterShip player;
    uint8_t die,kind;
    if(!g || g->game_over)return 0u;
    e->active=0u;
    e->kind=ST_ENC_NONE;
    p=&st_politics[g->galaxy.systems[g->current].market.politics];
    while(e->ticks_left){
        --e->ticks_left;
        die=(uint8_t)st_random(&g->galaxy,(uint16_t)(44u-2u*g->difficulty));
        kind=st_enc_roll_kind(die,g->difficulty,g->ship_type==0u,
                              e->raided,p->pirates,p->police,p->traders,g->police_score);
        if(kind==ST_ENC_NONE)continue;
        params.kind=kind;
        params.difficulty=g->difficulty;
        params.politics=g->galaxy.systems[g->current].market.politics;
        params.player_worth=worth(g);
        params.police_record=g->police_score;
        params.wild_aboard=0u; /* Quest passenger not yet in port */
        player=player_ship(g);
        if(st_enc_session_start(&e->session,&player,&params,groll,g)){
            e->active=1u;
            e->kind=kind;
            return 1u;
        }
    }
    return 0u;
}
void st_game_begin_encounter_route(STGame *g){
    memset(&g->encounter,0,sizeof(g->encounter));
    g->encounter.ticks_left=ST_ROUTE_ROLLS;
    (void)st_game_encounter_next(g);
}
uint8_t st_game_encounter_action(STGame *g,uint8_t action){
    STEncounterState *e=&g->encounter;
    STEncounterTurn t;
    uint8_t phase;
    if(!e->active || g->game_over)return ST_ENC_OUTCOME_INVALID;
    st_enc_session_step(&e->session,action,&t,groll,g);
    if(!t.accepted)return ST_ENC_OUTCOME_INVALID;
    sync_player(g);
    phase=t.phase;
    if(phase==ST_ENC_ACTIVE)return ST_ENC_OUTCOME_STILL_FIGHTING;
    if(phase==ST_ENC_LOST || phase==ST_ENC_BOTH_LOST){
        g->game_over=1u;e->active=0u;e->ticks_left=0u;
        return ST_ENC_OUTCOME_DESTROYED;
    }
    if(phase==ST_ENC_WON){
        if(t.reward_credits>ST_MAX_CREDITS-g->credits)g->credits=ST_MAX_CREDITS;
        else g->credits+=(uint32_t)t.reward_credits;
        g->reputation=(uint16_t)(g->reputation+e->session.reputation_gain);
        (void)st_game_encounter_next(g);
        return ST_ENC_OUTCOME_WON;
    }
    if(phase==ST_ENC_IGNORED || phase==ST_ENC_ESCAPED ||
       phase==ST_ENC_OPPONENT_ESCAPED){
        (void)st_game_encounter_next(g);
        return phase==ST_ENC_ESCAPED?ST_ENC_OUTCOME_ESCAPED:ST_ENC_OUTCOME_ADVANCED;
    }
    return ST_ENC_OUTCOME_INVALID;
}
