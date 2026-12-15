/* Space Trader 1.2.2 Src/Traveler.c, Skill.c, SystemInfoEvent.c.
 * Original copyright (C) 2000-2005 Pieter Spronck, GPL-2.0-or-later.
 * Unique home worlds, triangular 1..10 skills, highest skill per role,
 * and daily wages of three times the four-skill sum.
 * Port placement uses a separate seeded stream to preserve market/encounter
 * RNG parity with earlier Starport saves; Palm seed identity is not claimed.
 */
#ifdef __SDCC
#pragma bank 13
#endif
#include "mercenary.h"
#include "crew.h"
#include <string.h>

static uint8_t roll(uint32_t *state,uint8_t bound){
#if defined(ST_SUB2_REFERENCE) || defined(ST_RNG_LEGACY) || defined(ST_GENERATION_REFERENCE)
    uint32_t x=*state;
    x^=x<<13;x^=x>>17;x^=x<<5;*state=x;
    return (uint8_t)((uint16_t)x%bound);
#else
    return st_seed_roll(state,bound);
#endif
}
static uint8_t random_skill(uint32_t *state){
    uint8_t a=roll(state,5u);
    return (uint8_t)(1u+a+roll(state,6u));
}
void st_mercenary_init(STGame *g) ST_GAME_BANKED {
    uint32_t seed=0x27d4eb2dUL;
    uint8_t i,j,home,a,b;
#ifndef ST_QUEST_SEED_REFERENCE
    uint8_t occupied[ST_SYSTEMS];
    memset(occupied,0,sizeof(occupied));
    occupied[50u]=1u; /* Kravat reserved for Zeethibal. */
#endif
    memset(&g->mercenaries,0,sizeof(g->mercenaries));
    seed=st_quest_init_seed(&g->galaxy,seed,0u);
    if(!seed)seed=1u;
    for(i=0;i<ST_MERCENARIES;i++){
#ifdef ST_QUEST_SEED_REFERENCE
        do{
            home=roll(&seed,ST_SYSTEMS);
            for(j=0;j<i;j++)if(g->mercenaries.home[j]==home)break;
        }while(home==50u || j<i);
#else
        do {home=roll(&seed,ST_SYSTEMS);}while(occupied[home]);
        occupied[home]=1u;
#endif
        g->mercenaries.home[i]=home;
        for(j=0;j<2u;j++){
            a=random_skill(&seed);b=random_skill(&seed);
            g->mercenaries.skills[i][j]=(uint8_t)(a|(b<<4));
        }
    }
    /* Palm generates Zeethibal's initial skills even before he can be hired.
     * Enemy crews can draw that roster entry; the Wild reward replaces it. */
    for(j=0;j<2u;j++){
        a=random_skill(&seed);b=random_skill(&seed);
        g->mercenaries.skills[ST_MERCENARIES][j]=(uint8_t)(a|(b<<4));
    }
}
uint8_t st_mercenary_skill(const STGame *g,uint8_t id,uint8_t skill) ST_GAME_BANKED {
    uint8_t packed;
    if(!id || id>ST_MERC_ZEETHIBAL || skill>=4u)return 0u;
    if(id==ST_MERC_ZEETHIBAL){
        if(g->wild.status!=2u)return 0u;
        packed=g->wild.zeethibal[skill>>1];
    }else packed=g->mercenaries.skills[id-1u][skill>>1];
    return (skill&1u) ? (uint8_t)(packed>>4) : (uint8_t)(packed&15u);
}
uint8_t st_mercenary_valid(const STGame *g) ST_GAME_BANKED {
    uint8_t i,j,k,home,packed,a,b;
    for(i=0;i<ST_MERCENARIES;i++){
        home=g->mercenaries.home[i];
        if(home>=ST_SYSTEMS || home==50u)return 0u;
        for(j=0;j<i;j++)if(g->mercenaries.home[j]==home)return 0u;
        for(k=0;k<2u;k++){
            packed=g->mercenaries.skills[i][k];a=(uint8_t)(packed&15u);b=(uint8_t)(packed>>4);
            if(!a || a>10u || !b || b>10u)return 0u;
        }
    }
    for(k=0;k<2u;k++){
        packed=g->mercenaries.skills[ST_MERCENARIES][k];
        a=(uint8_t)(packed&15u);b=(uint8_t)(packed>>4);
        if(!a || a>10u || !b || b>10u)return 0u;
    }
    a=g->mercenaries.aboard[0];b=g->mercenaries.aboard[1];
    i=g->wild.status==2u ? ST_MERC_ZEETHIBAL : ST_MERCENARIES;
    return a<=i && b<=i && (!b || (a && a!=b));
}
uint8_t st_mercenary_count(const STGame *g) ST_GAME_BANKED {
    return (uint8_t)((g->mercenaries.aboard[0]!=0u)+(g->mercenaries.aboard[1]!=0u));
}
uint8_t st_mercenary_offer(const STGame *g) ST_GAME_BANKED {
    uint8_t id;
    if(g->wild.status==2u && g->current==50u && g->mercenaries.aboard[0]!=ST_MERC_ZEETHIBAL &&
       g->mercenaries.aboard[1]!=ST_MERC_ZEETHIBAL)return ST_MERC_ZEETHIBAL;
    for(id=1u;id<=ST_MERCENARIES;id++)
        if(g->mercenaries.home[id-1u]==g->current &&
           g->mercenaries.aboard[0]!=id && g->mercenaries.aboard[1]!=id)return id;
    return 0u;
}
static uint8_t best_except(const STGame *g,uint8_t skill,uint8_t base,uint8_t omit){
    uint8_t i,v;
    for(i=0;i<ST_MERC_SLOTS;i++){
        if(i==omit)continue;
        v=st_mercenary_skill(g,g->mercenaries.aboard[i],skill);
        if(v>base)base=v;
    }
    return base;
}
/* Live, roster and equipment previews share one calculation, including
 * bonuses and the final cap. Keep it in this bank with the roster rules:
 * no temporary STGame copy, live roster mutation or fixed-bank helper. */
static uint8_t effective_skill(const STGame *g,uint8_t skill,uint8_t candidate,const int8_t *gadgets,uint8_t omit){
    uint8_t base,bonus=0u,value;
    if(!g)return 1u;
    if(skill==ST_SKILL_PILOT){
        base=g->commander_pilot;
        if(st_loadout_has(gadgets,ST_GADGET_NAVIGATING))bonus+=ST_GADGET_SKILL_BONUS;
        if(st_loadout_has(gadgets,ST_GADGET_CLOAKING))bonus+=ST_GADGET_CLOAK_PILOT_BONUS;
    }else if(skill==ST_SKILL_FIGHTER){
        base=g->commander_fighter;
        if(st_loadout_has(gadgets,ST_GADGET_TARGETING))bonus=ST_GADGET_SKILL_BONUS;
    }else if(skill==ST_SKILL_TRADER)base=g->commander_trader;
    else if(skill==ST_SKILL_ENGINEER){
        base=g->commander_engineer;
        if(st_loadout_has(gadgets,ST_GADGET_AUTO_REPAIR))bonus=ST_GADGET_SKILL_BONUS;
    }else return 1u;
    base=best_except(g,skill,base,omit);
    if(candidate){
        value=st_mercenary_skill(g,candidate,skill);
        if(value>base)base=value;
    }
    if(skill==ST_SKILL_TRADER && g->campaign_extra.jarek==2u)++base;
    base+=bonus;
    /* Space Trader 1.2.2 Skill.c AdaptDifficulty: +1 on Beginner/Easy,
     * -1 (but minimum 1) on Impossible, unchanged on Normal/Hard.
     */
    if(g->difficulty<=1u)++base;
    else if(g->difficulty==4u && base>1u)--base;
    /* Carry forward the effect of a contract saved by the expanded v7 preview. */
    if(st_crew_has_role(g,skill))base+=ST_CREW_SKILL_BONUS;
    return base>12u+bonus ? 12u+bonus : base;
}
uint8_t st_game_effective_skill(const STGame *g,uint8_t skill) ST_GAME_BANKED {
    return effective_skill(g,skill,0u,g?g->gadget:0,ST_MERC_SLOTS);
}
uint8_t st_loadout_skill(const STGame *g,uint8_t skill,const int8_t *gadgets) ST_GAME_BANKED {
    return effective_skill(g,skill,0u,gadgets,ST_MERC_SLOTS);
}
uint8_t st_game_skill_after_hire(const STGame *g,uint8_t id,uint8_t skill) ST_GAME_BANKED {
    return effective_skill(g,skill,g && st_mercenary_hire_status(g,id)==ST_TRADE_OK?id:0u,g?g->gadget:0,ST_MERC_SLOTS);
}
uint8_t st_game_skill_after_dismiss(const STGame *g,uint8_t slot,uint8_t skill) ST_GAME_BANKED {
    if(!g || g->game_over || g->encounter.active || slot>=ST_MERC_SLOTS)
        return st_game_effective_skill(g,skill);
    return effective_skill(g,skill,0u,g->gadget,slot);
}
uint8_t st_mercenary_wage(const STGame *g,uint8_t id) ST_GAME_BANKED {
    uint8_t k,sum=0u;
    /* Zeethibal's free services are the reward for delivering Wild. */
    if(id==ST_MERC_ZEETHIBAL && g->wild.status==2u)return 0u;
    for(k=0;k<4u;k++)sum+=st_mercenary_skill(g,id,k);
    return (uint8_t)(3u*sum);
}
uint8_t st_mercenary_hire_status(const STGame *g,uint8_t id) ST_GAME_BANKED {
    uint8_t i;
    if(g->game_over || g->encounter.active || !id || st_mercenary_offer(g)!=id)
        return ST_TRADE_UNAVAILABLE;
    if(st_crew_occupied_berths(g)>=st_crew_capacity(g->ship_type))return ST_TRADE_NO_SLOT;
    for(i=0;i<ST_MERC_SLOTS;i++)if(!g->mercenaries.aboard[i])return ST_TRADE_OK;
    return ST_TRADE_NO_SLOT;
}
uint8_t st_mercenary_hire(STGame *g,uint8_t id) ST_GAME_BANKED {
    uint8_t i,status=st_mercenary_hire_status(g,id);
    if(status!=ST_TRADE_OK)return status;
    for(i=0;i<ST_MERC_SLOTS;i++)if(!g->mercenaries.aboard[i]){
        g->mercenaries.aboard[i]=id;
        st_crew_refresh(g);
        return ST_TRADE_OK;
    }
    return ST_TRADE_NO_SLOT;
}
uint8_t st_mercenary_dismiss(STGame *g,uint8_t slot) ST_GAME_BANKED {
    if(g->game_over || g->encounter.active || slot>=ST_MERC_SLOTS)return ST_TRADE_UNAVAILABLE;
    if(!g->mercenaries.aboard[slot])return ST_TRADE_NONE;
    if(slot==0u)g->mercenaries.aboard[0]=g->mercenaries.aboard[1];
    g->mercenaries.aboard[1]=0u;
    st_crew_refresh(g);
    return ST_TRADE_OK;
}
