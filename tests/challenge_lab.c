/* Isolated experimental scenarios. Earlier profiles are reproducible diagnostics.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include "challenge_lab.h"
#include "galaxy.h"
#include <string.h>
/* Name, base, exact weights, ship/gear trials, fill, crew, old knobs, mode, scenario. */
static const STLabProfile profiles[]={
    {"classic",ST_LAB_ANY_DIFFICULTY,0,0,0,0,0,0,ST_LAB_CLASSIC,0},
    {"fleet-only",3,1,0,0,0,0,0,ST_LAB_DIAGNOSTIC,0},
    {"veteran",3,0,0,1,0,0,0,ST_LAB_DIAGNOSTIC,0},
    {"elite",3,1,1,1,25,0,0,ST_LAB_DIAGNOSTIC,0},
    {"impossible-plus",4,1,1,1,0,1,ST_LAB_WARZONE,ST_LAB_DIAGNOSTIC,0},
    {"warzone-legacy",3,1,1,1,25,0,ST_LAB_WARZONE,ST_LAB_DIAGNOSTIC,0},
    {"trade-war",3,0,0,0,0,0,ST_LAB_TRADE_WAR,ST_LAB_DIAGNOSTIC,0},
    {"police-state-legacy",3,0,0,0,0,0,ST_LAB_POLICE_STATE,ST_LAB_DIAGNOSTIC,0},
    {"hostile-frontier",3,0,0,0,0,0,ST_LAB_FRONTIER,ST_LAB_DIAGNOSTIC,0},
    {"scarce-resources",3,0,0,0,0,0,ST_LAB_SCARCE,ST_LAB_DIAGNOSTIC,0},
    {"high-stakes",3,0,0,0,0,0,ST_LAB_HIGH_STAKES,ST_LAB_DIAGNOSTIC,0},
    {"hard-plus-six",3,0,0,0,0,0,0,ST_LAB_DIAGNOSTIC,0},
    {"impossible-plus-mix",4,1,1,1,0,1,35,ST_LAB_DIAGNOSTIC,0},
    {"warzone",3,1,1,1,25,0,0,ST_LAB_CUSTOM,ST_SCENARIO_WARZONE},
    {"trade-embargo",3,0,0,0,0,0,0,ST_LAB_CUSTOM,ST_SCENARIO_EMBARGO},
    {"police-state",3,0,0,0,0,0,0,ST_LAB_CUSTOM,ST_SCENARIO_POLICE},
    {"wormhole-network",3,0,0,0,0,0,0,ST_LAB_CUSTOM,ST_SCENARIO_NETWORK},
    {"hard-plus",3,0,0,0,0,0,0,ST_LAB_HARD_PLUS,0},
    {"impossible-plus-v2",4,1,1,1,0,1,0,ST_LAB_IMPOSSIBLE_PLUS,0},
    {"impossible-plus-v3",4,1,2,1,0,1,0,ST_LAB_IMPOSSIBLE_PLUS,0}
};
static STLabProfile custom,active;
static const STLabProfile *requested=&profiles[0];
const STLabProfile *st_lab_profile=&profiles[0];
uint8_t st_lab_skill_budget=20u;
static const char *scenario_name(uint8_t s){
    switch(s){case 1:return "warzone";case 2:return "trade-embargo";case 4:return "police-state";case 8:return "wormhole-network";default:return 0;}
}
static void combat(STLabProfile *p){
    if((p->mask&ST_LAB_WARZONE) || p->scenario==ST_SCENARIO_WARZONE){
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
    custom=(STLabProfile){"custom",difficulty,0,0,0,0,0,mask,ST_LAB_DIAGNOSTIC,0};
    combat(&custom);requested=&custom;st_lab_profile=requested;return 1;
}
uint8_t st_lab_scenario_select(uint8_t difficulty,uint8_t scenario,uint8_t mode){
    const char *name=scenario_name(scenario);
    if(!name || difficulty>=ST_DIFFICULTIES || (mode!=ST_LAB_CUSTOM && mode!=ST_LAB_HARD_PLUS) ||
       (mode==ST_LAB_HARD_PLUS && (difficulty!=3u || !(scenario&ST_SCENARIO_CORE))))return 0;
    custom=(STLabProfile){mode==ST_LAB_HARD_PLUS?"hard-plus":name,difficulty,0,0,0,0,0,0,mode,scenario};
    combat(&custom);requested=&custom;st_lab_profile=requested;return 1;
}
void st_lab_begin(uint32_t seed){
    active=*requested;
    if((active.mode==ST_LAB_HARD_PLUS && !active.scenario) || !strcmp(active.name,"hard-plus-six")){
        /* Calibration-only random draw. The progression layer chooses an
         * undiscovered scenario explicitly and passes it to scenario_select. */
        seed^=0x6d2b79f5UL;seed^=seed>>16;seed*=0x7feb352dUL;seed^=seed>>15;
        if(active.mode==ST_LAB_HARD_PLUS)active.scenario=(uint8_t)(1u<<(seed%3u));
        else active.mask=(uint8_t)(1u<<(seed%6u));
        combat(&active);
    }
    st_lab_profile=&active;
}
const char *st_lab_requested_name(void){return requested->name;}
uint8_t st_lab_mask(void){return st_lab_profile->mask;}
uint8_t st_lab_scenario(void){return st_lab_profile->scenario;}
uint8_t st_lab_mode(void){return st_lab_profile->mode;}
uint8_t st_lab_cost(uint8_t base){
    return (st_lab_mask()&ST_LAB_SCARCE)?(uint8_t)((base*125u+99u)/100u):base;
}
uint16_t st_lab_patrol_range(uint16_t base){
    return ((st_lab_mask()&ST_LAB_POLICE_STATE)||st_lab_scenario()==ST_SCENARIO_POLICE)?(uint16_t)(base/2u):base;
}
uint8_t st_lab_pirates(uint8_t base){
    if(st_lab_scenario()==ST_SCENARIO_POLICE)return (uint8_t)(base/2u);
    if(st_lab_scenario()==ST_SCENARIO_WARZONE || st_lab_mode()==ST_LAB_IMPOSSIBLE_PLUS)
        return base>=4u?(uint8_t)(base+1u):base;
    return (st_lab_mask()&ST_LAB_FRONTIER) && base ? (uint8_t)(base+2u):base;
}
uint8_t st_lab_police(uint8_t base){
    return st_lab_scenario()==ST_SCENARIO_POLICE && base && base<7u?(uint8_t)(base>=5u?7u:base+2u):base;
}
uint8_t st_lab_export_allowed(uint8_t x,uint8_t good){
    if(st_lab_scenario()!=ST_SCENARIO_EMBARGO && st_lab_mode()!=ST_LAB_IMPOSSIBLE_PLUS)return 1u;
    /* Visible fixed blocs: west cannot sell robots to departing captains,
     * east cannot sell machines. Imports, quest cargo and all other goods
     * remain available under original rules. No hidden dice or surcharges. */
    return !((x<ST_GALAXY_WIDTH/2u && good==ST_GOOD_ROBOTS) ||
             (x>=ST_GALAXY_WIDTH/2u && good==ST_GOOD_MACHINES));
}
uint8_t st_lab_reverse_wormholes(void){return st_lab_scenario()==ST_SCENARIO_NETWORK;}
uint16_t st_lab_recovery_fee(void){return (st_lab_mask()&ST_LAB_HIGH_STAKES)?1500u:500u;}
uint8_t st_lab_applies(const STOpponentParams *p){
    if(!p || p->difficulty!=st_lab_profile->base_difficulty)return 0u;
    if(st_lab_scenario()==ST_SCENARIO_WARZONE)
        return p->kind==ST_ENC_PIRATE && st_politics[p->politics].pirates>=4u;
    return p->kind==ST_ENC_PIRATE || p->kind==ST_ENC_POLICE;
}
uint8_t st_lab_ship_roll(uint8_t die){
    if(die>=100u)return 255u;
    return die==99u?ST_BUYABLE_SHIPS-1u:st_enc_catalog_roll(ST_OPP_ROLL_SHIP,(uint8_t)(die+1u));
}
