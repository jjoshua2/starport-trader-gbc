/* Experimental profile data. Values are hypotheses, not approved modes.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "challenge_lab.h"
#include <string.h>
/* name, base, exact weights, extra ship rolls, extra gear rolls,
 * chance of filling one otherwise empty slot, enemy combat-skill bonus */
static const STLabProfile profiles[]={
    {"classic",ST_LAB_ANY_DIFFICULTY,0u,0u,0u,0u,0u},
    {"fleet-only",3u,1u,0u,0u,0u,0u},
    {"veteran",3u,0u,0u,1u,0u,0u},
    {"elite",3u,1u,1u,1u,25u,0u},
    {"impossible-plus",4u,1u,1u,1u,0u,1u}
};
const STLabProfile *st_lab_profile=&profiles[0];
uint8_t st_lab_skill_budget=20u;
int st_lab_select(const char *name){
    unsigned i;
    for(i=0;i<sizeof(profiles)/sizeof(profiles[0]);i++)if(!strcmp(name,profiles[i].name)){
        st_lab_profile=&profiles[i];return 1;
    }
    return 0;
}
uint8_t st_lab_applies(const STOpponentParams *p){
    return p && p->difficulty==st_lab_profile->base_difficulty &&
        (p->kind==ST_ENC_PIRATE || p->kind==ST_ENC_POLICE);
}
uint8_t st_lab_ship_roll(uint8_t die){
    if(die>=100u)return 255u;
    /* Palm-inclusive rule evaluated at the next die = exclusive rule;
     * handle the last bucket explicitly because the public helper rejects 100. */
    return die==99u?ST_BUYABLE_SHIPS-1u:st_enc_catalog_roll(ST_OPP_ROLL_SHIP,(uint8_t)(die+1u));
}
