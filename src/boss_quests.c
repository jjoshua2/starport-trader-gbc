/* Source: Space Trader 1.2.2 Traveler.c, Global.c, Encounter.c,
 * SpecialEvent.c, SystemInfoEvent.c, Skill.c and QuestEvent.c.
 * Copyright (C) 2000-2005 Pieter Spronck. GPL-2.0-or-later.
 */
#ifdef __SDCC
#pragma bank 15
#endif
#include "boss_quests.h"
#include "news.h"
#include "campaign.h"
#include <string.h>

/* Keep original fixed destinations and every already-persisted offer intact. */
static uint8_t occupied(const STGame *g,uint8_t w){
    uint8_t i;
    switch(w){
        case 0:case 6:case 17:case 22:case 32:case 41:case 50:
        case 59:case 67:case 82:case 109:case 118:return 1u;
    }
    if(w==g->campaign_extra.jarek_location || w==g->campaign_extra.invasion_location ||
       w==g->wild.location || w==g->lottery_location)return 1u;
    for(i=0u;i<ST_CAMPAIGN_LOCATIONS;i++)if(w==g->campaign.locations[i])return 1u;
    for(i=0u;i<ST_CARGO_QUEST_LOCATIONS;i++)if(w==g->cargo_quests.locations[i])return 1u;
    return 0u;
}
static uint8_t place(const STGame *g,uint32_t *seed){
    uint8_t w,i;
    for(i=0u;i<ST_SYSTEMS;i++){
#if defined(ST_SUB2_REFERENCE) || defined(ST_RNG_LEGACY) || defined(ST_GENERATION_REFERENCE)
        uint32_t x=*seed;
        x^=x<<13;x^=x>>17;x^=x<<5;*seed=x;
        w=(uint8_t)(1u+x%(ST_SYSTEMS-1u));
#else
        w=(uint8_t)(1u+st_seed_roll(seed,ST_SYSTEMS-1u));
#endif
        if(w!=g->current && w!=g->monster_offer && !occupied(g,w))return w;
    }
    for(w=1u;w<ST_SYSTEMS;w++)
        if(w!=g->current && w!=g->monster_offer && !occupied(g,w))return w;
    return ST_EVENT_NO_LOCATION;
}
uint16_t st_boss_monster_hull(const STGame *g) ST_GAME_BANKED {
    return (uint16_t)(g->monster_hull_bytes[0]|((uint16_t)g->monster_hull_bytes[1]<<8));
}
void st_boss_set_monster_hull(STGame *g,uint16_t hull) ST_GAME_BANKED {
    g->monster_hull_bytes[0]=(uint8_t)hull;g->monster_hull_bytes[1]=(uint8_t)(hull>>8);
}
void st_boss_init(STGame *g) ST_GAME_BANKED {
    uint32_t seed=0x3c6ef372UL;
    g->monster_offer=g->dragonfly_offer=ST_EVENT_NO_LOCATION;
    g->monster_status=g->dragonfly_status=0u;
    st_boss_set_monster_hull(g,500u);
    seed=st_quest_init_seed(&g->galaxy,seed,0u);
    if(!seed)seed=1u;
    g->monster_offer=place(g,&seed);
    g->dragonfly_offer=place(g,&seed);
}
/* The Palm placement loop used AND for independent exclusion rules.
 * Reserve an actually unused wormhole destination or omit the quest,
 * as the original intended when all six are occupied. Existing events,
 * including imported lottery and boss offers, never move. */
static uint8_t scarab_occupied(const STGame *g,uint8_t w){
    return occupied(g,w) || w==g->monster_offer || w==g->dragonfly_offer;
}
void st_scarab_init(STGame *g) ST_GAME_BANKED {
    uint32_t seed=0x7f4a7c15UL;
    uint8_t i,w,start;
    g->scarab_offer=g->scarab_exit=ST_EVENT_NO_LOCATION;
    g->scarab_status=0u;
    seed=st_quest_init_seed(&g->galaxy,seed,0u);
    start=(uint8_t)(seed%ST_WORMHOLES);
    for(i=0u;i<ST_WORMHOLES;i++){
        w=g->galaxy.wormholes[(uint8_t)((start+i)%ST_WORMHOLES)];
        if(w<ST_SYSTEMS && w!=g->current && !scarab_occupied(g,w)){
            g->scarab_exit=w;break;
        }
    }
    if(g->scarab_exit==ST_EVENT_NO_LOCATION)return;
    start=(uint8_t)((seed>>8)%ST_SYSTEMS);
    for(i=0u;i<ST_SYSTEMS;i++){
        w=(uint8_t)(((uint16_t)start+i)%ST_SYSTEMS);
        if(w!=g->current && w!=g->scarab_exit && !scarab_occupied(g,w)){
            g->scarab_offer=w;return;
        }
    }
    g->scarab_exit=ST_EVENT_NO_LOCATION;
}
uint8_t st_scarab_valid(const STGame *g) ST_GAME_BANKED {
    uint8_t i,w=g->scarab_exit,offer=g->scarab_offer;
    if(g->scarab_status>ST_SCARAB_SPENT)return 0u;
    if(w==ST_EVENT_NO_LOCATION)return !g->scarab_status && offer==ST_EVENT_NO_LOCATION &&
        !(g->encounter.active && g->encounter.kind==ST_ENC_SCARAB);
    if(w>=ST_SYSTEMS || scarab_occupied(g,w))return 0u;
    for(i=0u;i<ST_WORMHOLES;i++)if(g->galaxy.wormholes[i]==w)break;
    if(i==ST_WORMHOLES)return 0u;
    if(g->scarab_status){
        if(offer!=ST_EVENT_NO_LOCATION)return 0u;
    }else if(offer>=ST_SYSTEMS || offer==w || scarab_occupied(g,offer))return 0u;
    if(g->encounter.active && g->encounter.kind==ST_ENC_SCARAB)
        return g->scarab_status==ST_SCARAB_HUNT && g->current==w &&
            g->encounter.session.opponent.kind==ST_ENC_SCARAB &&
            g->encounter.session.opponent.ship.ship_type==ST_BOSS_SCARAB_SHIP;
    return 1u;
}
void st_scarab_ship_replaced(STGame *g) ST_GAME_BANKED {
    if(g->scarab_status==ST_SCARAB_UPGRADED)g->scarab_status=ST_SCARAB_SPENT;
}
uint8_t st_boss_valid(const STGame *g) ST_GAME_BANKED {
    uint16_t hull=st_boss_monster_hull(g);
    uint8_t m=g->monster_offer,d=g->dragonfly_offer;
    if(g->monster_status>3u || g->dragonfly_status>7u || hull>500u)return 0u;
    if(g->monster_status<2u && !hull)return 0u;
    if(g->monster_status>=2u && hull)return 0u;
    if(m!=ST_EVENT_NO_LOCATION && (m>=ST_SYSTEMS || occupied(g,m) || g->monster_status || m==d))return 0u;
    if(d!=ST_EVENT_NO_LOCATION && (d>=ST_SYSTEMS || occupied(g,d) || g->dragonfly_status))return 0u;
    if(g->encounter.active && g->encounter.kind==ST_ENC_MONSTER)
        return g->monster_status==1u && g->current==ST_BOSS_ACAMAR &&
               g->encounter.session.opponent.kind==ST_ENC_MONSTER &&
               g->encounter.session.opponent.ship.ship_type==ST_BOSS_MONSTER_SHIP;
    if(g->encounter.active && g->encounter.kind==ST_ENC_DRAGONFLY)
        return g->dragonfly_status==4u && g->current==ST_BOSS_ZALKON &&
               g->encounter.session.opponent.kind==ST_ENC_DRAGONFLY &&
               g->encounter.session.opponent.ship.ship_type==ST_BOSS_DRAGONFLY_SHIP;
    return 1u;
}
uint8_t st_boss_dragonfly_target(uint8_t status) ST_GAME_BANKED {
    switch(status){
        case 1u:return ST_BOSS_BARATAS;
        case 2u:return ST_BOSS_MELINA;
        case 3u:return ST_BOSS_REGULAS;
        default:return ST_BOSS_ZALKON;
    }
}
uint8_t st_boss_open_quests(const STGame *g) ST_GAME_BANKED {
    return (uint8_t)((g->monster_status==1u)+
        ((g->dragonfly_status>=1u && g->dragonfly_status<=4u) || g->dragonfly_status==6u)+
        (g->scarab_status==ST_SCARAB_HUNT));
}
uint8_t st_boss_event(const STGame *g) ST_GAME_BANKED {
    uint8_t d=g->dragonfly_status;
    if(g->game_over || g->encounter.active || g->current>=ST_SYSTEMS)return ST_EVENT_NONE;
    if(g->current==ST_BOSS_ACAMAR && g->monster_status==2u)return ST_EVENT_MONSTER_REWARD;
    if(d>=1u && d<=3u && g->current==st_boss_dragonfly_target(d))return ST_EVENT_DRAGONFLY_CLUE;
    if(g->current==ST_BOSS_ZALKON && d==5u)return ST_EVENT_DRAGONFLY_REWARD;
    if(g->current==ST_BOSS_ZALKON && d==6u)return ST_EVENT_LIGHTNING_SHIELD;
    if(g->current==g->scarab_exit){
        if(g->scarab_status==ST_SCARAB_KILLED)return ST_EVENT_SCARAB_DESTROYED;
        if(g->scarab_status==ST_SCARAB_REWARD)return ST_EVENT_HULL_UPGRADE;
    }
    if(g->current==g->scarab_offer && !g->scarab_status && g->reputation>=40u &&
       st_campaign_open_quests(g)<=3u)return ST_EVENT_SCARAB_OFFER;
    if(g->current==g->monster_offer && !g->monster_status && st_campaign_open_quests(g)<=3u)return ST_EVENT_MONSTER_OFFER;
    if(g->current==g->dragonfly_offer && !d && g->police_score>=-5 && st_campaign_open_quests(g)<=3u)return ST_EVENT_DRAGONFLY_OFFER;
    return ST_EVENT_NONE;
}
uint8_t st_lightning_shield_slot(const STGame *g) ST_GAME_BANKED {
    uint8_t i;
    for(i=0u;i<st_shiptypes[g->ship_type].shield_slots;i++)if(g->shield[i]<0)return i;
    return ST_SLOTS;
}
uint8_t st_boss_accept(STGame *g,uint8_t event) ST_GAME_BANKED {
    uint8_t i;
    if(st_boss_event(g)!=event)return ST_TRADE_UNAVAILABLE;
    st_news_note_local(g,event); /* Only mapped events are guaranteed to succeed. */
    switch(event){
        case ST_EVENT_SCARAB_OFFER:g->scarab_offer=ST_EVENT_NO_LOCATION;g->scarab_status=ST_SCARAB_HUNT;break;
        case ST_EVENT_SCARAB_DESTROYED:g->scarab_status=ST_SCARAB_REWARD;break;
        case ST_EVENT_HULL_UPGRADE:g->scarab_status=ST_SCARAB_UPGRADED;g->hull+=ST_SCARAB_HULL_BONUS;break;
        case ST_EVENT_MONSTER_OFFER:g->monster_offer=ST_EVENT_NO_LOCATION;g->monster_status=1u;break;
        case ST_EVENT_MONSTER_REWARD:
            g->credits=g->credits>ST_MAX_CREDITS-15000UL?ST_MAX_CREDITS:g->credits+15000UL;
            g->monster_status=3u;break;
        case ST_EVENT_DRAGONFLY_OFFER:g->dragonfly_offer=ST_EVENT_NO_LOCATION;g->dragonfly_status=1u;break;
        case ST_EVENT_DRAGONFLY_CLUE:++g->dragonfly_status;break;
        case ST_EVENT_DRAGONFLY_REWARD:g->dragonfly_status=6u;break;
        case ST_EVENT_LIGHTNING_SHIELD:
            i=st_lightning_shield_slot(g);
            if(i==ST_SLOTS)return ST_TRADE_NO_SLOT;
            g->shield[i]=2;g->shield_strength[i]=st_shields[2].power;g->dragonfly_status=7u;break;
        default:return ST_TRADE_UNAVAILABLE;
    }
    return ST_TRADE_OK;
}
void st_boss_advance(STGame *g) ST_GAME_BANKED {
    uint16_t hull=st_boss_monster_hull(g);
    if(g->monster_status!=1u || hull>=500u)return;
    hull=(uint16_t)((uint32_t)hull*105UL/100UL);
    st_boss_set_monster_hull(g,hull>500u?500u:hull);
}
uint8_t st_boss_due(const STGame *g) ST_GAME_BANKED {
    if(g->monster_status==1u && g->current==ST_BOSS_ACAMAR)return ST_ENC_MONSTER;
    if(g->dragonfly_status==4u && g->current==ST_BOSS_ZALKON)return ST_ENC_DRAGONFLY;
    return ST_ENC_NONE;
}
static uint8_t adapt(uint8_t skill,uint8_t d){
    if(d<2u)return skill+1u;
    if(d==4u && skill>1u)return skill-1u;
    return skill;
}
void st_boss_start(STGame *g,const STEncounterShip *player,uint8_t kind) ST_GAME_BANKED {
    STEncounterState *e=&g->encounter;
    STEncounterSession *s=&e->session;
    STOpponent *opp=&s->opponent;
    uint8_t d=g->difficulty,i;
    if(!kind)return;
    memset(s,0,sizeof(*s));
    s->player=*player;s->difficulty=d;s->police_record=g->police_score;
    s->phase=ST_ENC_ACTIVE;
    e->kind=opp->kind=kind;e->active=1u;
    opp->ship.ship_type=kind==ST_ENC_MONSTER?ST_BOSS_MONSTER_SHIP:
        kind==ST_ENC_SCARAB?ST_BOSS_SCARAB_SHIP:ST_BOSS_DRAGONFLY_SHIP;
    opp->ship.ship_size=st_shiptypes[opp->ship.ship_type].size;
    opp->ship.max_hull=st_shiptypes[opp->ship.ship_type].hull_strength;
    opp->ship.hull=kind==ST_ENC_MONSTER?st_boss_monster_hull(g):opp->ship.max_hull;
    opp->fuel=1u;opp->crew_count=1u;opp->trader=adapt(1u,d);
    memset(opp->ship.weapon,-1,sizeof(opp->ship.weapon));
    memset(opp->ship.shield,-1,sizeof(opp->ship.shield));
    memset(opp->gadget,-1,sizeof(opp->gadget));
    if(kind==ST_ENC_MONSTER){
        opp->ship.pilot=opp->ship.fighter=adapt((uint8_t)(8u+d),d);
        opp->ship.engineer=adapt((uint8_t)(1u+d),d);
        for(i=0u;i<ST_SLOTS;i++)opp->ship.weapon[i]=2;
    }else if(kind==ST_ENC_SCARAB){
        opp->ship.pilot=adapt((uint8_t)(5u+d),d);
        opp->ship.fighter=opp->ship.engineer=adapt((uint8_t)(6u+d),d);
        opp->ship.weapon[0]=opp->ship.weapon[1]=2;
    }else{
        opp->ship.pilot=adapt((uint8_t)(4u+d),d);
        opp->ship.fighter=opp->ship.engineer=adapt((uint8_t)(6u+d+ST_GADGET_SKILL_BONUS),d);
        opp->ship.weapon[0]=2;opp->ship.weapon[1]=0;
        opp->gadget[0]=ST_GADGET_AUTO_REPAIR;opp->gadget[1]=ST_GADGET_TARGETING;
        for(i=0u;i<ST_SLOTS;i++){opp->ship.shield[i]=2;opp->ship.shield_strength[i]=st_shields[2].power;}
    }
    s->hostile=!(st_game_has_gadget(g,ST_GADGET_CLOAKING) && player->engineer>opp->ship.engineer);
}
void st_boss_won(STGame *g,uint8_t kind) ST_GAME_BANKED {
    if(kind==ST_ENC_MONSTER && g->monster_status==1u){
        g->monster_status=2u;st_boss_set_monster_hull(g,0u);
    }else if(kind==ST_ENC_DRAGONFLY && g->dragonfly_status==4u)g->dragonfly_status=5u;
    else if(kind==ST_ENC_SCARAB && g->scarab_status==ST_SCARAB_HUNT)g->scarab_status=ST_SCARAB_KILLED;
}
