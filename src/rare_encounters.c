/* Source: Pieter Spronck's Space Trader 1.2.2 Traveler.c, Encounter.c,
 * Skill.c, Cargo.c and Global.c. GPL-2.0-or-later.
 */
#ifdef __SDCC
#pragma bank 14
#endif
#include "rare_encounters.h"
#include "campaign.h"
#include "cargo_quests.h"
#include "crew.h"
#include <string.h>

static uint8_t captain(uint8_t kind){
    return kind>=ST_ENC_AHAB && kind<=ST_ENC_HUIE;
}
static uint8_t bottle(uint8_t kind){
    return kind==ST_ENC_BOTTLE_OLD || kind==ST_ENC_BOTTLE_GOOD;
}
static uint8_t bit(uint8_t kind){
    return (uint8_t)(1u<<(kind-ST_ENC_MARIE));
}
static uint8_t gift_slot(const STGame *g,uint8_t kind){
    uint8_t i=ST_SLOTS;
    while(i){
        --i;
        if(kind==ST_ENC_AHAB ? g->shield[i]==1 : g->weapon[i]==2)return i;
    }
    return ST_SLOTS;
}
static uint8_t skill(const STGame *g,uint8_t kind){
    return kind==ST_ENC_AHAB ? g->commander_pilot :
           kind==ST_ENC_CONRAD ? g->commander_engineer : g->commander_trader;
}
uint8_t st_rare_eligible(const STGame *g,uint8_t kind) ST_GAME_BANKED {
    if(kind<ST_ENC_MARIE || kind>ST_ENC_BOTTLE_GOOD || (g->rare_seen&bit(kind)))return 0u;
    if(captain(kind))return g->police_score> -10 && skill(g,kind)<10u && gift_slot(g,kind)<ST_SLOTS;
    return 1u;
}
uint8_t st_rare_pick(STGame *g) ST_GAME_BANKED {
    uint8_t kind;
    if(g->days<=10u || st_random(&g->galaxy,1000u)>=5u)return ST_ENC_NONE;
    kind=(uint8_t)(ST_ENC_MARIE+st_random(&g->galaxy,6u));
    return st_rare_eligible(g,kind)?kind:ST_ENC_NONE;
}
uint8_t st_rare_valid(const STGame *g) ST_GAME_BANKED {
    uint8_t kind=g->encounter.kind,type=g->encounter.session.opponent.ship.ship_type;
    if((g->rare_seen&~ST_RARE_ALL) || g->marie_pending>1u || (g->rare_news&~63u))return 0u;
    if(g->marie_pending && !(g->rare_seen&1u))return 0u;
    if(!g->encounter.active || kind<ST_ENC_MARIE)return 1u;
    if(kind==ST_ENC_CUSTOMS)
        return (g->rare_seen&1u) && !g->marie_pending && type<ST_BUYABLE_SHIPS &&
               g->encounter.session.opponent.kind==ST_ENC_POLICE;
    if(kind>ST_ENC_BOTTLE_GOOD || !(g->rare_seen&bit(kind)) ||
       g->encounter.session.opponent.kind!=kind)return 0u;
    if(captain(kind))return type==9u;
    if(bottle(kind))return g->days>10u && type==14u && !g->encounter.session.hostile && g->encounter.session.phase==ST_ENC_ACTIVE;
    return type<ST_BUYABLE_SHIPS && !g->encounter.session.hostile;
}
static uint8_t adapt(uint8_t n,uint8_t d){
    return d<2u?(uint8_t)(n+1u):d==4u && n>1u?(uint8_t)(n-1u):n;
}
uint8_t st_rare_start(STGame *g,const STEncounterShip *player,const STOpponentParams *params,
                      uint8_t kind,STEncounterRoll roll) ST_GAME_BANKED {
    STEncounterState *e=&g->encounter;
    STEncounterSession *s=&e->session;
    STOpponent *o=&s->opponent;
    STOpponentParams ordinary;
    uint8_t i,d=g->difficulty;
    if(kind!=ST_ENC_CUSTOMS && !st_rare_eligible(g,kind))return 0u;
    memset(s,0,sizeof(*s));
    s->player=*player;s->difficulty=d;s->police_record=g->police_score;
    s->phase=ST_ENC_ACTIVE;
    if(kind==ST_ENC_MARIE || kind==ST_ENC_CUSTOMS || bottle(kind)){
        ordinary=*params;ordinary.kind=kind==ST_ENC_CUSTOMS?ST_ENC_POLICE:ST_ENC_TRADER;
        if(!st_enc_generate_opponent(o,&ordinary,roll,g))return 0u;
        if(kind==ST_ENC_MARIE){
            memset(o->cargo,0,sizeof(o->cargo));
            o->cargo[ST_GOOD_CRYSTALS]=st_shiptypes[o->ship.ship_type].cargo_bays<5u?
                st_shiptypes[o->ship.ship_type].cargo_bays:5u;
        }
        if(bottle(kind)){
            /* Keep the original trader-generation RNG consumption. */
            memset(o,0,sizeof(*o));
            for(i=0u;i<ST_SLOTS;i++)o->ship.weapon[i]=o->ship.shield[i]=o->gadget[i]=-1;
            o->ship.ship_type=14u;o->ship.ship_size=st_shiptypes[14u].size;
            o->ship.hull=o->ship.max_hull=10u;
        }
    }else{
        for(i=0u;i<ST_SLOTS;i++)o->ship.weapon[i]=o->ship.shield[i]=o->gadget[i]=-1;
        if(captain(kind)){
            o->ship.ship_type=9u;
            o->ship.pilot=o->ship.fighter=adapt(13u,d);
            o->ship.engineer=o->trader=adapt(10u,d);
            o->crew_count=1u;
            o->gadget[0]=ST_GADGET_TARGETING;o->gadget[1]=ST_GADGET_NAVIGATING;
            for(i=0u;i<ST_SLOTS;i++){
                o->ship.weapon[i]=2;o->ship.shield[i]=1;o->ship.shield_strength[i]=st_shields[1].power;
            }
        }else o->ship.ship_type=14u; /* no stale trader gear on a floating bottle */
        o->ship.ship_size=st_shiptypes[o->ship.ship_type].size;
        o->ship.hull=o->ship.max_hull=st_shiptypes[o->ship.ship_type].hull_strength;
        o->fuel=st_shiptypes[o->ship.ship_type].fuel_tanks;
    }
    if(kind!=ST_ENC_CUSTOMS){g->rare_seen|=bit(kind);o->kind=kind;}
    else g->marie_pending=0u;
    e->kind=kind;e->active=1u;
    return 1u;
}
static uint8_t *skill_at(STGame *g,uint8_t i){
    switch(i){
        case 0:return &g->commander_pilot;
        case 1:return &g->commander_fighter;
        case 2:return &g->commander_trader;
        default:return &g->commander_engineer;
    }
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
static void tonic(STGame *g,uint8_t kind){
    uint8_t s[4],before[4];
    s[0]=g->commander_pilot;s[1]=g->commander_fighter;s[2]=g->commander_trader;s[3]=g->commander_engineer;
    if(kind==ST_ENC_BOTTLE_GOOD){
        increase(g,s);if(g->difficulty<3u)increase(g,s);
    }else if(g->difficulty<3u){
        if(!capped(s)){
            memcpy(before,s,sizeof(s));
            do{increase(g,s);decrease(g,s,1u);}while(!memcmp(s,before,sizeof(s)));
        }
    }else{
        increase(g,s);increase(g,s);decrease(g,s,3u);
    }
    g->commander_pilot=s[0];g->commander_fighter=s[1];g->commander_trader=s[2];g->commander_engineer=s[3];
    st_crew_refresh(g);
}
uint8_t st_rare_training_gain(const STGame *g,uint8_t kind) ST_GAME_BANKED {
    uint8_t current=skill(g,kind);
    if(!captain(kind) || current>=10u)return 0u;
    return g->difficulty<3u && current<9u?2u:1u;
}
static uint8_t train(STGame *g,uint8_t kind){
    uint8_t i=gift_slot(g,kind),gain=st_rare_training_gain(g,kind),*value;
    if(i>=ST_SLOTS || !gain)return 0u;
    value=skill_at(g,kind==ST_ENC_AHAB?0u:kind==ST_ENC_CONRAD?3u:2u);
    if(kind==ST_ENC_AHAB){
        for(;i+1u<ST_SLOTS;i++){g->shield[i]=g->shield[i+1u];g->shield_strength[i]=g->shield_strength[i+1u];}
        g->shield[ST_SLOTS-1u]=-1;g->shield_strength[ST_SLOTS-1u]=0u;
    }else{
        for(;i+1u<ST_SLOTS;i++)g->weapon[i]=g->weapon[i+1u];
        g->weapon[ST_SLOTS-1u]=-1;
    }
    *value+=gain;
    st_crew_refresh(g);return 1u;
}
uint8_t st_rare_options(const STGame *g,uint8_t actions[4]) ST_GAME_BANKED {
    uint8_t kind=g->encounter.kind,n=0u;
    if(kind==ST_ENC_CUSTOMS){
        /* Older preview records may still label a provoked patrol CUSTOMS.
         * Use the ordinary hostile/retreat menu for those records too. */
        if(g->encounter.session.hostile)return 0u;
        actions[0]=ST_ENC_ACTION_YIELD;actions[1]=ST_ENC_ACTION_FLEE;actions[2]=ST_ENC_ACTION_ATTACK;
        return 3u;
    }
    if(captain(kind) && g->encounter.session.hostile)return 0u; /* ordinary fight menu */
    if(kind<ST_ENC_MARIE || kind>ST_ENC_BOTTLE_GOOD)return 0u;
    actions[n++]=ST_ENC_ACTION_IGNORE;
    if(captain(kind)){actions[n++]=ST_ENC_ACTION_MEET;actions[n++]=ST_ENC_ACTION_ATTACK;}
    else if(bottle(kind))actions[n++]=ST_ENC_ACTION_DRINK;
    else{
        if(g->encounter.session.opponent.cargo[ST_GOOD_CRYSTALS] &&
           st_game_hold(g)<st_game_cargo_bays(g))actions[n++]=ST_ENC_ACTION_LOOT;
        if((g->marie_pending || g->encounter.session.opponent.cargo[ST_GOOD_CRYSTALS]) && st_game_hold(g))actions[n++]=ST_ENC_ACTION_JETTISON;
    }
    return n;
}
uint8_t st_rare_action(STGame *g,uint8_t action) ST_GAME_BANKED {
    STEncounterState *e=&g->encounter;
    uint8_t kind=e->kind;
    int16_t score;
    if(kind<ST_ENC_MARIE)return ST_RARE_CONTINUE;
    if(kind==ST_ENC_CUSTOMS){
        if(action==ST_ENC_ACTION_YIELD && !e->session.hostile){
            if(g->wild.status==1u || st_reactor_active(g)){st_campaign_wild_arrest(g);return ST_ENC_OUTCOME_ARRESTED;}
            if(g->police_score> -5)st_game_set_police_score(g,-5);
            g->cargo[ST_GOOD_BLASTERS]=g->cargo[ST_GOOD_CRYSTALS]=0u;
            g->cost_basis[ST_GOOD_BLASTERS]=g->cost_basis[ST_GOOD_CRYSTALS]=0u;
            (void)st_game_encounter_next(g);return ST_ENC_OUTCOME_SEIZED;
        }
        /* Palm Encounter.c switches POSTMARIEPOLICEENCOUNTER to POLICEATTACK
         * before ExecuteAction on either provocation. The normal session
         * handles attack penalties, retaliation, retreat and kill penalties. */
        if(action==ST_ENC_ACTION_ATTACK){
            e->kind=ST_ENC_POLICE;
            return ST_RARE_CONTINUE;
        }
        if(action==ST_ENC_ACTION_FLEE && !e->session.opponent_fleeing){
            if(!e->session.hostile){
                score=g->police_score;
                score=score>=-10?-10:score<INT16_MIN+3?INT16_MIN:(int16_t)(score-3);
                e->session.police_record=score;e->session.hostile=1u;e->session.provoked=1u;
            }
            e->kind=ST_ENC_POLICE;
            return ST_RARE_CONTINUE;
        }
        /* Also handle a hostile CUSTOMS state saved by an earlier preview.
         * Reject illegal actions before changing the contact kind. */
        if(e->session.hostile &&
           ((action==ST_ENC_ACTION_IGNORE && e->session.opponent_fleeing) ||
            (action==ST_ENC_ACTION_YIELD && !e->session.opponent_fleeing && g->police_score>-70))){
            e->kind=ST_ENC_POLICE;
            return ST_RARE_CONTINUE;
        }
        return ST_ENC_OUTCOME_INVALID; /* original customs cannot be bribed */
    }
    if(captain(kind)){
        if(action==ST_ENC_ACTION_ATTACK){
            score=g->police_score;
            if(score> -30)score=-30;
            e->session.police_record=score<INT16_MIN+2?INT16_MIN:(int16_t)(score-2);
            g->rare_news|=(uint8_t)(1u<<(kind-ST_ENC_AHAB));
            return ST_RARE_CONTINUE;
        }
        if(e->session.hostile)return ST_RARE_CONTINUE;
        if(action==ST_ENC_ACTION_MEET){
            if(!train(g,kind))return ST_ENC_OUTCOME_INVALID;
            (void)st_game_encounter_next(g);return ST_ENC_OUTCOME_TRAINED;
        }
    }else if(bottle(kind) && action==ST_ENC_ACTION_DRINK){
        tonic(g,kind);(void)st_game_encounter_next(g);return kind==ST_ENC_BOTTLE_GOOD?ST_ENC_OUTCOME_TONIC_GOOD:ST_ENC_OUTCOME_TONIC_OLD;
    }else if(kind==ST_ENC_MARIE && action==ST_ENC_ACTION_LOOT){
        if(!e->session.opponent.cargo[ST_GOOD_CRYSTALS] ||
           st_game_hold(g)>=st_game_cargo_bays(g))return ST_ENC_OUTCOME_INVALID;
        --e->session.opponent.cargo[ST_GOOD_CRYSTALS];++g->cargo[ST_GOOD_CRYSTALS];
        g->marie_pending=1u;return ST_ENC_OUTCOME_SALVAGED;
    }
    if(action==ST_ENC_ACTION_IGNORE || action==ST_ENC_ACTION_FLEE){
        (void)st_game_encounter_next(g);return ST_ENC_OUTCOME_ADVANCED;
    }
    return ST_ENC_OUTCOME_INVALID;
}
void st_rare_victory(STGame *g) ST_GAME_BANKED {
    uint8_t kind=g->encounter.kind,i;
    if(!captain(kind))return;
    i=(uint8_t)(kind-ST_ENC_AHAB);
    g->rare_news=(uint8_t)((g->rare_news&~(1u<<i)) | (1u<<(i+3u)));
    if(g->reputation<300u)g->reputation=300u;
    else g->reputation=g->reputation>UINT16_MAX-100u?UINT16_MAX:(uint16_t)(g->reputation+100u);
}
