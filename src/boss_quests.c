/* Adapted from Pieter Spronck's Space Trader 1.2.2 Traveler.c, Global.c,
 * QuestEvent.c, SpecialEvent.c, Encounter.c and Skill.c.
 * Copyright (C) 2000-2005 Pieter Spronck. GPL-2.0-or-later.
 */
#ifdef __SDCC
#pragma bank 14
#endif
#include "boss_quests.h"
#include "campaign.h"
#include <string.h>

static uint8_t unavailable(const STGame *g,uint8_t w){
    uint8_t i;
    switch(w){
        case 0:case 6:case 17:case 22:case 32:case 41:case 50:
        case 59:case 67:case 82:case 109:case 118:return 1u;
    }
    if(w==g->campaign_extra.jarek_location || w==g->campaign_extra.invasion_location ||
       w==g->wild.location || w==g->lottery_location)return 1u;
    for(i=0u;i<ST_CAMPAIGN_LOCATIONS;i++)if(g->campaign.locations[i]==w)return 1u;
    for(i=0u;i<ST_CARGO_QUEST_LOCATIONS;i++)if(g->cargo_quests.locations[i]==w)return 1u;
    return 0u;
}
uint8_t st_boss_reserved(const STGame *g,uint8_t world) ST_GAME_BANKED {
    return world<ST_SYSTEMS && (world==g->bosses.monster_offer || world==g->bosses.dragonfly_offer);
}
static uint8_t place(const STGame *g,uint32_t seed){
    uint8_t i,w;
    /* Walk every world from a seeded offset; no market RNG draws or collisions. */
    for(i=0u;i<ST_SYSTEMS;i++){
        w=(uint8_t)((seed+i)%ST_SYSTEMS);
        if(w!=g->current && !unavailable(g,w) && !st_boss_reserved(g,w))return w;
    }
    return ST_EVENT_NO_LOCATION;
}
static void set_monster_hull(STGame *g,uint16_t hull){
    g->bosses.monster_hull[0]=(uint8_t)hull;
    g->bosses.monster_hull[1]=(uint8_t)(hull>>8);
}
uint16_t st_monster_hull(const STGame *g) ST_GAME_BANKED {
    return (uint16_t)(g->bosses.monster_hull[0]|((uint16_t)g->bosses.monster_hull[1]<<8));
}
void st_boss_init(STGame *g) ST_GAME_BANKED {
    uint32_t seed=0x811c9dc5UL;
    uint8_t i;
    memset(&g->bosses,0,sizeof(g->bosses));
    g->bosses.monster_offer=g->bosses.dragonfly_offer=ST_EVENT_NO_LOCATION;
    set_monster_hull(g,ST_MONSTER_MAX_HULL);
    for(i=0u;i<ST_SYSTEMS;i++)
        seed=(seed^g->galaxy.systems[i].x^((uint32_t)g->galaxy.systems[i].y<<8))*16777619UL;
    g->bosses.monster_offer=place(g,seed);
    g->bosses.dragonfly_offer=place(g,seed^0xa341316cUL);
}
uint8_t st_boss_valid(const STGame *g) ST_GAME_BANKED {
    uint8_t m=g->bosses.monster_offer,d=g->bosses.dragonfly_offer;
    uint16_t hull=st_monster_hull(g);
    if(g->bosses.monster>ST_MONSTER_COMPLETE || g->bosses.dragonfly>ST_DRAGONFLY_COMPLETE ||
       hull>ST_MONSTER_MAX_HULL)return 0u;
    if(g->bosses.monster>=ST_MONSTER_KILLED ? hull!=0u : hull==0u)return 0u;
    if(m!=ST_EVENT_NO_LOCATION && (m>=ST_SYSTEMS || unavailable(g,m) || g->bosses.monster))return 0u;
    if(d!=ST_EVENT_NO_LOCATION && (d>=ST_SYSTEMS || unavailable(g,d) || d==m || g->bosses.dragonfly))return 0u;
    if(g->encounter.active && g->encounter.kind==ST_ENC_MONSTER)
        return g->bosses.monster==1u && g->current==ST_BOSS_ACAMAR &&
               g->encounter.session.opponent.kind==ST_ENC_MONSTER &&
               g->encounter.session.opponent.ship.ship_type==ST_SHIP_MONSTER;
    if(g->encounter.active && g->encounter.kind==ST_ENC_DRAGONFLY)
        return g->bosses.dragonfly==4u && g->current==ST_BOSS_ZALKON &&
               g->encounter.session.opponent.kind==ST_ENC_DRAGONFLY &&
               g->encounter.session.opponent.ship.ship_type==ST_SHIP_DRAGONFLY;
    return 1u;
}
uint8_t st_boss_open(const STGame *g) ST_GAME_BANKED {
    return (uint8_t)((g->bosses.monster==1u)+(g->bosses.dragonfly>=1u && g->bosses.dragonfly<=ST_DRAGONFLY_REWARD));
}
uint8_t st_boss_event(const STGame *g) ST_GAME_BANKED {
    uint8_t w=g->current;
    if(g->game_over || g->encounter.active || w>=ST_SYSTEMS)return ST_EVENT_NONE;
    if(w==ST_BOSS_ACAMAR && g->bosses.monster==ST_MONSTER_KILLED)return ST_EVENT_MONSTER_REWARD;
    if(w==ST_BOSS_BARATAS && g->bosses.dragonfly==1u)return ST_EVENT_DRAGONFLY_BARATAS;
    if(w==ST_BOSS_MELINA && g->bosses.dragonfly==2u)return ST_EVENT_DRAGONFLY_MELINA;
    if(w==ST_BOSS_REGULAS && g->bosses.dragonfly==3u)return ST_EVENT_DRAGONFLY_REGULAS;
    if(w==ST_BOSS_ZALKON){
        if(g->bosses.dragonfly==ST_DRAGONFLY_KILLED)return ST_EVENT_DRAGONFLY_KILLED;
        if(g->bosses.dragonfly==ST_DRAGONFLY_REWARD)return ST_EVENT_LIGHTNING_SHIELD;
    }
    if(st_campaign_open_quests(g)>3u)return ST_EVENT_NONE;
    if(w==g->bosses.monster_offer && !g->bosses.monster)return ST_EVENT_MONSTER_OFFER;
    if(w==g->bosses.dragonfly_offer && !g->bosses.dragonfly && g->police_score>=-5)return ST_EVENT_DRAGONFLY_OFFER;
    return ST_EVENT_NONE;
}
uint8_t st_boss_accept(STGame *g,uint8_t event) ST_GAME_BANKED {
    uint8_t i;
    if(st_boss_event(g)!=event)return ST_TRADE_UNAVAILABLE;
    switch(event){
        case ST_EVENT_MONSTER_OFFER:
            g->bosses.monster=1u;g->bosses.monster_offer=ST_EVENT_NO_LOCATION;break;
        case ST_EVENT_MONSTER_REWARD:
            g->credits=g->credits>ST_MAX_CREDITS-ST_MONSTER_REWARD ? ST_MAX_CREDITS : g->credits+ST_MONSTER_REWARD;
            g->bosses.monster=ST_MONSTER_COMPLETE;break;
        case ST_EVENT_DRAGONFLY_OFFER:
            g->bosses.dragonfly=1u;g->bosses.dragonfly_offer=ST_EVENT_NO_LOCATION;break;
        case ST_EVENT_DRAGONFLY_BARATAS:case ST_EVENT_DRAGONFLY_MELINA:
        case ST_EVENT_DRAGONFLY_REGULAS:case ST_EVENT_DRAGONFLY_KILLED:
            ++g->bosses.dragonfly;break;
        case ST_EVENT_LIGHTNING_SHIELD:
            for(i=0u;i<st_shiptypes[g->ship_type].shield_slots;i++)if(g->shield[i]<0)break;
            if(i>=st_shiptypes[g->ship_type].shield_slots)return ST_TRADE_NO_SLOT;
            g->shield[i]=2;g->shield_strength[i]=st_shields[2].power;
            g->bosses.dragonfly=ST_DRAGONFLY_COMPLETE;break;
        default:return ST_TRADE_UNAVAILABLE;
    }
    return ST_TRADE_OK;
}
void st_boss_advance(STGame *g) ST_GAME_BANKED {
    uint16_t hull;
    if(g->bosses.monster!=1u)return;
    hull=(uint16_t)(st_monster_hull(g)*105UL/100UL);
    set_monster_hull(g,hull>ST_MONSTER_MAX_HULL?ST_MONSTER_MAX_HULL:hull);
}
static uint8_t adapt(uint8_t skill,uint8_t difficulty){
    if(difficulty<=1u)return (uint8_t)(skill+1u);
    if(difficulty==4u && skill>1u)return (uint8_t)(skill-1u);
    return skill;
}
/* Last click on the route overrides an ordinary encounter (Traveler.c). */
uint8_t st_boss_contact(STGame *g,const STEncounterShip *player) ST_GAME_BANKED {
    STEncounterSession *s=&g->encounter.session;
    STOpponent *o=&s->opponent;
    uint8_t kind,type,i,d=g->difficulty;
    if(g->encounter.ticks_left)return 0u;
    if(g->current==ST_BOSS_ACAMAR && g->bosses.monster==1u){
        kind=ST_ENC_MONSTER;type=ST_SHIP_MONSTER;
    }else if(g->current==ST_BOSS_ZALKON && g->bosses.dragonfly==4u){
        kind=ST_ENC_DRAGONFLY;type=ST_SHIP_DRAGONFLY;
    }else return 0u;
    memset(s,0,sizeof(*s));
    s->player=*player;s->difficulty=d;s->police_record=g->police_score;
    o->kind=kind;o->ship.ship_type=type;o->ship.ship_size=st_shiptypes[type].size;
    o->ship.max_hull=st_shiptypes[type].hull_strength;o->ship.hull=o->ship.max_hull;
    o->fuel=1u;o->crew_count=1u;o->trader=adapt(1u,d);
    for(i=0u;i<ST_SLOTS;i++){
        o->ship.weapon[i]=o->ship.shield[i]=o->gadget[i]=-1;
    }
    if(kind==ST_ENC_MONSTER){
        o->ship.hull=st_monster_hull(g);
        o->ship.pilot=o->ship.fighter=adapt((uint8_t)(8u+d),d);
        o->ship.engineer=adapt((uint8_t)(1u+d),d);
        for(i=0u;i<ST_SLOTS;i++)o->ship.weapon[i]=2;
    }else{
        o->ship.pilot=adapt((uint8_t)(4u+d),d);
        o->ship.fighter=o->ship.engineer=adapt((uint8_t)(6u+d+ST_GADGET_SKILL_BONUS),d);
        o->ship.weapon[0]=2;o->ship.weapon[1]=0;
        o->gadget[0]=ST_GADGET_AUTO_REPAIR;o->gadget[1]=ST_GADGET_TARGETING;
        for(i=0u;i<ST_SLOTS;i++){
            o->ship.shield[i]=2;o->ship.shield_strength[i]=st_shields[2].power;
        }
    }
    s->hostile=!(st_game_has_gadget(g,ST_GADGET_CLOAKING) && player->engineer>o->ship.engineer);
    g->encounter.kind=kind;g->encounter.active=1u;
    return 1u;
}
void st_boss_resolve(STGame *g,uint8_t kind,uint8_t phase) ST_GAME_BANKED {
    if(kind==ST_ENC_MONSTER && g->bosses.monster==1u){
        if(phase==ST_ENC_WON){g->bosses.monster=ST_MONSTER_KILLED;set_monster_hull(g,0u);}
        else if(phase==ST_ENC_ESCAPED || phase==ST_ENC_IGNORED)
            set_monster_hull(g,g->encounter.session.opponent.ship.hull);
    }else if(kind==ST_ENC_DRAGONFLY && phase==ST_ENC_WON && g->bosses.dragonfly==4u)
        g->bosses.dragonfly=ST_DRAGONFLY_KILLED;
}
