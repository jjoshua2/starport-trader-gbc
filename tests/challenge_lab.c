/* Experimental profiles; no released difficulty IDs. GPL-2.0-or-later */
#include "challenge_lab.h"
#include <string.h>
/* Name, base, weights, ship/gear trials, fill, crew bonus, modifiers, mode. */
static const STLabProfile profiles[]={
    {"classic",ST_LAB_ANY_DIFFICULTY,0u,0u,0u,0u,0u,0u,ST_LAB_CLASSIC},
    {"fleet-only",3u,1u,0u,0u,0u,0u,0u,ST_LAB_DIAGNOSTIC},
    {"veteran",3u,0u,0u,1u,0u,0u,0u,ST_LAB_DIAGNOSTIC},
    {"elite",3u,1u,1u,1u,25u,0u,0u,ST_LAB_DIAGNOSTIC},
    {"impossible-plus",4u,1u,1u,1u,0u,1u,ST_LAB_WARZONE,ST_LAB_IMPOSSIBLE_PLUS},
    {"warzone",3u,1u,1u,1u,25u,0u,ST_LAB_WARZONE,ST_LAB_CUSTOM},
    {"trade-war",3u,0u,0u,0u,0u,0u,ST_LAB_TRADE_WAR,ST_LAB_CUSTOM},
    {"police-state",3u,0u,0u,0u,0u,0u,ST_LAB_POLICE_STATE,ST_LAB_CUSTOM},
    {"hostile-frontier",3u,0u,0u,0u,0u,0u,ST_LAB_FRONTIER,ST_LAB_CUSTOM},
    {"scarce-resources",3u,0u,0u,0u,0u,0u,ST_LAB_SCARCE,ST_LAB_CUSTOM},
    {"high-stakes",3u,0u,0u,0u,0u,0u,ST_LAB_HIGH_STAKES,ST_LAB_CUSTOM},
    {"hard-plus",3u,0u,0u,0u,0u,0u,0u,ST_LAB_HARD_PLUS},
    {"impossible-plus-mix",4u,1u,1u,1u,0u,1u,ST_LAB_WARZONE|ST_LAB_TRADE_WAR|ST_LAB_HIGH_STAKES,ST_LAB_IMPOSSIBLE_PLUS}
};
static STLabProfile custom,active;
static const STLabProfile *requested=&profiles[0];
const STLabProfile *st_lab_profile=&profiles[0];
uint8_t st_lab_skill_budget=20u;
static void combat(STLabProfile *p){
    if(p->mask&ST_LAB_WARZONE){
        p->exact_ship_weights=1u;p->ship_trials=1u;p->gear_trials=1u;
        p->fill_percent=p->base_difficulty==4u?0u:25u;
    }
}
int st_lab_select(const char *name){
    unsigned i;
    for(i=0;i<sizeof(profiles)/sizeof(profiles[0]);i++)if(!strcmp(name,profiles[i].name)){
        requested=&profiles[i];st_lab_profile=requested;return 1;
    }
    return 0;
}
int st_lab_custom(uint8_t difficulty,uint8_t mask){
    if(difficulty<3u || difficulty>4u || !mask || (mask&~ST_LAB_MODIFIERS))return 0;
    custom=(STLabProfile){"custom",difficulty,0u,0u,0u,0u,0u,mask,ST_LAB_CUSTOM};
    combat(&custom);requested=&custom;st_lab_profile=requested;return 1;
}
void st_lab_begin(uint32_t seed){
    active=*requested;
    if(active.mode==ST_LAB_HARD_PLUS){
        /* Separate deterministic selection; no galaxy or policy RNG draw. */
        seed^=0x6d2b79f5UL;seed^=seed>>16;seed*=0x7feb352dUL;seed^=seed>>15;
        active.mask=(uint8_t)(1u<<(seed%6u));combat(&active);
    }
    st_lab_profile=&active;
}
const char *st_lab_requested_name(void){return requested->name;}
uint8_t st_lab_mask(void){return st_lab_profile->mask;}
uint8_t st_lab_mode(void){return st_lab_profile->mode;}
uint8_t st_lab_cost(uint8_t base){
    return (st_lab_mask()&ST_LAB_SCARCE)?(uint8_t)((base*125u+99u)/100u):base;
}
uint16_t st_lab_patrol_range(uint16_t base){
    return (st_lab_mask()&ST_LAB_POLICE_STATE)?(uint16_t)(base/2u):base;
}
uint8_t st_lab_pirates(uint8_t base){
    return (st_lab_mask()&ST_LAB_FRONTIER) && base ? (uint8_t)(base+2u):base;
}
uint16_t st_lab_recovery_fee(void){return (st_lab_mask()&ST_LAB_HIGH_STAKES)?1500u:500u;}
uint8_t st_lab_applies(const STOpponentParams *p){
    return p && p->difficulty==st_lab_profile->base_difficulty &&
        (p->kind==ST_ENC_PIRATE || p->kind==ST_ENC_POLICE);
}
uint8_t st_lab_ship_roll(uint8_t die){
    if(die>=100u)return 255u;
    return die==99u?ST_BUYABLE_SHIPS-1u:st_enc_catalog_roll(ST_OPP_ROLL_SHIP,(uint8_t)(die+1u));
}
