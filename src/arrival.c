/* Source: Space Trader 1.2.2 Traveler.c, Travel.
 * Copyright (C) 2000-2005 Pieter Spronck; GPL-2.0-or-later adaptation.
 */
#ifdef __SDCC
#pragma bank 9
#endif
#include "game.h"
#include "cargo_quests.h"

void st_game_repair_tick(STGame *g,uint8_t engineer_roll) ST_GAME_BANKED {
    uint8_t i;
    uint16_t amount=engineer_roll>>1,maximum=st_game_hull_max(g);
    uint16_t hull=g->hull;
    /* Hull first, then twice the excess repair points to shields. The
     * Palm implementation passes unspent shield points to the next slot. */
    if(hull+amount>maximum){
        amount=(uint16_t)((hull+amount-maximum)*2u);
        g->hull=maximum;
    }else{
        g->hull=(uint16_t)(hull+amount);
        amount=0u;
    }
    for(i=0u;i<ST_SLOTS && amount;i++){
        uint16_t power,missing,repair;
        int8_t id=g->shield[i];
        if(id<0 || (uint8_t)id>=ST_SHIELDS)break;
        power=st_shields[id].power;
        missing=g->shield_strength[i]<power?(uint16_t)(power-g->shield_strength[i]):0u;
        repair=amount<missing?amount:missing;
        g->shield_strength[i]+=repair;
        amount-=repair;
    }
}
uint8_t st_game_og_reward(STGame *g) ST_GAME_BANKED {
    uint8_t i,slot;
    if(g->current!=70u || g->game_over || g->encounter.active)return 0u;
    for(i=0u;i<ST_GOODS;i++)if(g->cargo[i]!=1u)return 0u;
    for(slot=0u;slot<st_shiptypes[g->ship_type].shield_slots;slot++)
        if(g->shield[slot]<0)break;
    if(slot>=st_shiptypes[g->ship_type].shield_slots)return 0u;
    g->shield[slot]=2;g->shield_strength[slot]=st_shields[2].power;
    for(i=0u;i<ST_GOODS;i++){g->cargo[i]=0u;g->cost_basis[i]=0u;}
    g->cargo_quests.notice=ST_CARGO_NOTICE_OG;
    return 1u;
}
void st_game_finish_arrival(STGame *g) ST_GAME_BANKED {
    uint16_t maximum,repair;
    /* Only actual route completion calls this; a resumed pending encounter
     * must not replay the arrival reward or the final engineer roll. */
    if(!g->encounter.arrival_pending)return;
    g->encounter.arrival_pending=0u;
    if(g->game_over)return;
    maximum=st_game_hull_max(g);
    repair=st_random(&g->galaxy,st_game_effective_skill(g,ST_SKILL_ENGINEER));
    g->hull=(uint16_t)(g->hull+repair>maximum?maximum:g->hull+repair);
    /* Original paid automatic maintenance: refuel first, and only repair
     * if refueling is disabled or the tanks are now full. */
    if(g->preferences&ST_PREF_AUTO_FUEL)(void)st_game_refuel(g,255u);
    if((g->preferences&ST_PREF_AUTO_REPAIR) &&
       (!(g->preferences&ST_PREF_AUTO_FUEL) || g->fuel==st_game_fuel_tanks(g)))
        (void)st_game_repair(g,65535u);
    (void)st_game_og_reward(g);
}

/* Only initial ordinary safe contacts may be bypassed, never an inspection,
 * special event, combat, or surrender/plunder opportunity. */
uint8_t st_game_should_skip_contact(const STGame *g) ST_GAME_BANKED {
    const STEncounterState *e=&g->encounter;
    if(!e->active || e->session.phase!=ST_ENC_ACTIVE ||
       (e->session.hostile && !e->session.opponent_fleeing) ||
       e->session.opponent_surrendered || e->session.rounds)return 0u;
    switch(e->kind){
    case ST_ENC_POLICE:
        return (uint8_t)((e->session.police_pass || e->session.opponent_fleeing) &&
                         (g->preferences&ST_PREF_IGNORE_POLICE));
    case ST_ENC_PIRATE:
        return (uint8_t)((g->preferences&ST_PREF_IGNORE_PIRATES)!=0u);
    case ST_ENC_TRADER:
        return (uint8_t)((g->preferences&(e->orbit_offer!=ST_ENC_ACTION_IGNORE?
                             ST_PREF_IGNORE_ORBIT:ST_PREF_IGNORE_TRADERS))!=0u);
    default:return 0u;
    }
}
