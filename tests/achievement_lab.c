/* Read-only observer and event recorder. SPDX-License-Identifier: GPL-2.0-or-later */
#include "achievement_lab.h"
#include "career.h"
#include "campaign.h"
#include "boss_quests.h"
#include "cargo_quests.h"
#include "experiment.h"
#include <string.h>

const STAchievementInfo st_ach_catalog[ST_ACH_COUNT]={
#define ST_ACH(id,symbol,title,requirement,active,hidden,story) [id]={title,requirement,active,hidden,story},
#include "achievement_catalog.def"
#undef ST_ACH
};
uint8_t st_ach_has(const uint8_t *mask,unsigned id){
    return id<ST_ACH_COUNT && (mask[id>>3]&(1u<<(id&7u)))!=0;
}
static void set(uint8_t *mask,unsigned id){mask[id>>3]|=(uint8_t)(1u<<(id&7u));}
uint8_t st_ach_record(STAchievementState *s,unsigned id){
    if(id>=ST_ACH_COUNT || !st_ach_catalog[id].active || id==ST_ACH_ALL_DIFFICULTIES)return 0u;
    set(s->career,id);
    if(st_ach_has(s->profile,id))return 0u;
    set(s->profile,id);set(s->new_this_career,id);return 1u;
}
void st_ach_begin(STAchievementState *s){
    memset(s->career,0,sizeof(s->career));
    memset(s->new_this_career,0,sizeof(s->new_this_career));
    s->net_port_margin=0;
}
const char *st_ach_title(const uint8_t *profile,unsigned id){
    if(id>=ST_ACH_COUNT || !st_ach_catalog[id].active)return 0;
    return st_ach_catalog[id].hidden && !st_ach_has(profile,id)?"???":st_ach_catalog[id].title;
}
const char *st_ach_requirement(const uint8_t *profile,unsigned id){
    if(id>=ST_ACH_COUNT || !st_ach_catalog[id].active)return 0;
    return st_ach_catalog[id].hidden && !st_ach_has(profile,id)?"Hidden achievement":st_ach_catalog[id].requirement;
}
void st_ach_sale(STAchievementState *s,const STGame *before,const STGame *after,uint8_t good){
    int64_t margin;
    if(good>=ST_GOODS || before->cargo[good]<=after->cargo[good] ||
       before->cost_basis[good]<after->cost_basis[good] || after->credits<before->credits)return;
    /* Accepted port sale only; zero-cost acquired cargo also counts. */
    margin=(int64_t)(after->credits-before->credits)-
        (int64_t)(before->cost_basis[good]-after->cost_basis[good]);
    s->net_port_margin+=margin;
    if(margin>0)st_ach_record(s,ST_ACH_PROFIT);
    if(s->net_port_margin>=10000)st_ach_record(s,ST_ACH_MERCHANT);
}
void st_ach_quest(STAchievementState *s,uint8_t event){
    switch(event){
    case ST_EVENT_MEDICINE_DELIVERY:st_ach_record(s,ST_ACH_MEDICINE);break;
    case ST_EVENT_ARTIFACT_DELIVERY:st_ach_record(s,ST_ACH_ARTIFACT);break;
    case ST_EVENT_TRIBBLE_SELL:st_ach_record(s,ST_ACH_TRIBBLE_DEAL);break;
    case ST_EVENT_LOTTERY:st_ach_record(s,ST_ACH_LOTTERY);break;
    default:break;
    }
}
void st_ach_encounter(STAchievementState *s,const STGame *before,const STGame *after,uint8_t outcome){
    switch(outcome){
    case ST_ENC_OUTCOME_ESCAPED:
        if(before->encounter.session.hostile && !before->encounter.session.opponent_fleeing &&
           after->hull && !after->game_over && (uint32_t)after->hull*100u<=
            (uint32_t)st_game_hull_max(after)*15u)st_ach_record(s,ST_ACH_CLOSE_CALL);
        break;
    case ST_ENC_OUTCOME_RESCUED:st_ach_record(s,ST_ACH_SECOND_CHANCE);break;
    case ST_ENC_OUTCOME_BOARDED:st_ach_record(s,ST_ACH_BOARD);break;
    case ST_ENC_OUTCOME_TRAINED:st_ach_record(s,ST_ACH_CAPTAIN_TRAINING);break;
    case ST_ENC_OUTCOME_TONIC_GOOD:st_ach_record(s,ST_ACH_GOOD_TONIC);break;
    case ST_ENC_OUTCOME_TONIC_OLD:st_ach_record(s,ST_ACH_OLD_TONIC);break;
    default:break;
    }
}
static uint8_t fully_equipped(const STGame *g){
    const STShipType *t=&st_shiptypes[g->ship_type];
    unsigned i;
    if(!t->shield_slots)return 0;
    for(i=0;i<t->weapon_slots;i++)if(g->weapon[i]<0)return 0;
    for(i=0;i<t->shield_slots;i++)if(g->shield[i]<0)return 0;
    for(i=0;i<t->gadget_slots;i++)if(g->gadget[i]<0)return 0;
    return 1;
}
void st_ach_observe(STAchievementState *s,const STGame *g){
    unsigned i,worlds=0;
    int32_t worth;
    if(g->police_score< -70)st_ach_record(s,ST_ACH_PUBLIC_ENEMY);
    if(st_ach_has(s->career,ST_ACH_PUBLIC_ENEMY) && g->police_score>=-5)
        st_ach_record(s,ST_ACH_REFORMED);
    /* Match the legacy codec's proven persistent quest predicates.
     * Medicine/artifact use actual accepted delivery events. */
    if(g->monster_status>=2u)st_ach_record(s,ST_ACH_MONSTER);
    if(g->dragonfly_status>=5u)st_ach_record(s,ST_ACH_DRAGONFLY);
    if(g->scarab_status>=ST_SCARAB_KILLED)st_ach_record(s,ST_ACH_SCARAB);
    if(g->campaign_extra.invasion==ST_INVASION_REWARD || g->campaign_extra.invasion==ST_INVASION_COMPLETE)
        st_ach_record(s,ST_ACH_GEMULON);
    if(g->cargo_quests.reactor==ST_REACTOR_REWARD || g->cargo_quests.reactor==ST_REACTOR_COMPLETE)
        st_ach_record(s,ST_ACH_REACTOR);
    if(g->campaign_extra.jarek==2u)st_ach_record(s,ST_ACH_JAREK);
    if(g->wild.status==2u)st_ach_record(s,ST_ACH_WILD);
    if(g->experiment_status==ST_EX_READY || g->experiment_status==ST_EX_USED)
        st_ach_record(s,ST_ACH_EXPERIMENT);
    if(g->cargo_quests.notice==ST_CARGO_NOTICE_OG)st_ach_record(s,ST_ACH_OG);
    if(!g->encounter.active && !g->encounter.arrival_pending &&
       (g->game_over==0u || g->game_over==ST_CAREER_CHARTERED || g->game_over==ST_CAREER_RETIRED)){
        /* visited is marked before arrival; never award in-flight. */
        for(i=0;i<ST_SYSTEMS;i++)if(st_game_visited(g,(uint8_t)i))++worlds;
        if(worlds>=2u)st_ach_record(s,ST_ACH_FIRST_FLIGHT);
        if(worlds>=30u)st_ach_record(s,ST_ACH_EXPLORER);
        if(worlds==ST_SYSTEMS)st_ach_record(s,ST_ACH_CARTOGRAPHER);
        worth=st_career_worth(g);
        if(worth>=100000L)st_ach_record(s,ST_ACH_TYCOON);
        if(worth>=1000000L)st_ach_record(s,ST_ACH_MILLIONAIRE);
        if(fully_equipped(g))st_ach_record(s,ST_ACH_WELL_EQUIPPED);
    }
    if(g->game_over==ST_CAREER_CHARTERED && g->campaign.moon_bought &&
       g->difficulty<ST_DIFFICULTIES){
        st_ach_record(s,ST_ACH_FIRST_MOON);
        /* This host executable runs classic rules only. Future mode
         * metadata must distinguish unmodified victories from challenges. */
        st_ach_record(s,ST_ACH_MOON_BEGINNER+g->difficulty);
        for(i=ST_ACH_MOON_BEGINNER;i<=ST_ACH_MOON_IMPOSSIBLE;i++)
            if(!st_ach_has(s->profile,i))return;
        if(!st_ach_has(s->profile,ST_ACH_ALL_DIFFICULTIES)){
            set(s->profile,ST_ACH_ALL_DIFFICULTIES);
            set(s->new_this_career,ST_ACH_ALL_DIFFICULTIES);
        }
    }
}
void st_ach_story(const STAchievementState *s,const STGame *g,STAchievementStory *out){
    unsigned i;
    memset(out,0,sizeof(*out));
    if(g->game_over!=ST_CAREER_CHARTERED && g->game_over!=ST_CAREER_DEFEAT)return;
    if(!st_career_copy_name(out->name,g->commander_name))return;
    out->ending=g->game_over;
    for(i=0;i<ST_ACH_COUNT;i++){
        if(st_ach_catalog[i].story && st_ach_has(s->career,i)){
            set(out->facts,i);
            if(st_ach_has(s->new_this_career,i))set(out->new_facts,i);
        }
    }
}
