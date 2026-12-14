/* Read-only observer and event recorder. SPDX-License-Identifier: GPL-2.0-or-later */
#ifdef __SDCC
#pragma bank 81
#endif
#include "achievement_state.h"
#include "career.h"
#include "campaign.h"
#include "boss_quests.h"
#include "cargo_quests.h"
#include "experiment.h"
#include <string.h>
#include <limits.h>

#ifdef __SDCC
static const STAchievementInfo st_ach_catalog[ST_ACH_COUNT]={
#else
const STAchievementInfo st_ach_catalog[ST_ACH_COUNT]={
#endif
#define ST_ACH(id,symbol,title,requirement,hidden,story) [id]={title,requirement,hidden,story},
#include "achievement_catalog.def"
#undef ST_ACH
};
uint8_t st_ach_has(const uint8_t *mask,unsigned id) ST_ACH_BANKED {
    return id<ST_ACH_COUNT && (mask[id>>3]&(1u<<(id&7u)))!=0;
}
static void set(uint8_t *mask,unsigned id){mask[id>>3]|=(uint8_t)(1u<<(id&7u));}
static uint8_t profile_only(unsigned id){
    return id==ST_ACH_ALL_DIFFICULTIES || id==ST_ACH_FLEET || id==ST_ACH_ALL_MODIFIERS ||
           id==ST_ACH_LEGEND || id==ST_ACH_FLIGHT_SCHOOL || id==ST_ACH_COMPLETIONIST;
}
unsigned st_ach_completion_progress(const STAchievementState *s,unsigned *goal) ST_ACH_BANKED {
    unsigned i,earned=0u;
    *goal=0u;
    for(i=0u;i<ST_ACH_COUNT;i++)if(i!=ST_ACH_COMPLETIONIST){
        ++*goal;earned+=st_ach_has(s->profile,i);
    }
    return earned;
}
static void check_completion(STAchievementState *s){
    unsigned goal,earned;
    if(st_ach_has(s->profile,ST_ACH_COMPLETIONIST))return;
    earned=st_ach_completion_progress(s,&goal);
    if(earned==goal){set(s->profile,ST_ACH_COMPLETIONIST);set(s->new_this_career,ST_ACH_COMPLETIONIST);}
}
uint8_t st_ach_record(STAchievementState *s,unsigned id) ST_ACH_BANKED {
    if(id>=ST_ACH_COUNT || profile_only(id))return 0u;
    set(s->career,id);
    if(st_ach_has(s->profile,id))return 0u;
    set(s->profile,id);set(s->new_this_career,id);check_completion(s);return 1u;
}
void st_ach_begin(STAchievementState *s) ST_ACH_BANKED {
    memset(s->career,0,sizeof(s->career));
    memset(s->new_this_career,0,sizeof(s->new_this_career));
    s->margin_lo=s->margin_hi=0u;s->career_models=0u;s->pirate_victories=0u;s->pending_wormhole=0u;s->cargo_proof=0u;
    memset(&s->assignment,0,sizeof(s->assignment));
    s->mode=s->modifier_mask=s->mode_difficulty=0u;
    s->starting_budget=s->opponent_destroyed=0u;
}
static uint8_t valid_mode(uint8_t mode,uint8_t mask,uint8_t difficulty){
    if(mode>4u)return 0u;
    if(!mode)return !mask && !difficulty;
    if(difficulty>=ST_DIFFICULTIES)return 0u;
    if(mode==4u)return difficulty>=3u && !mask;
    if(mode==3u)return difficulty==4u && !mask;
    if(!mask || mask>8u || (mask&(mask-1u)))return 0u;
    if(mode==2u)return difficulty==3u && (mask&ST_ACH_CORE_SCENARIOS);
    return 1u;
}
uint8_t st_ach_mode(STAchievementState *s,uint8_t mode,uint8_t mask,uint8_t difficulty) ST_ACH_BANKED {
    if(!mode)difficulty=0u;
    if(!valid_mode(mode,mask,difficulty) || s->mode || s->modifier_mask || s->starting_budget)return 0u;
    s->mode=mode;s->modifier_mask=mask;s->mode_difficulty=difficulty;
    /* Native benchmarks can bypass unlock requirements. The strict setup
     * function below enforces profile discovery and moon progression. */
    if(mode==1u || mode==2u)s->discovered_core|=(uint8_t)(mask&ST_ACH_CORE_SCENARIOS);
    return 1u;
}
uint8_t st_ach_capture_start(STAchievementState *s,const STGame *g,uint8_t selected_budget) ST_ACH_BANKED {
    unsigned sum;
    if(!g || s->starting_budget || s->opponent_destroyed || selected_budget<20u || selected_budget>25u ||
       g->days || g->kills || g->game_over || !g->hull || g->encounter.active || g->encounter.arrival_pending ||
       g->difficulty>=ST_DIFFICULTIES || (s->mode && s->mode_difficulty!=g->difficulty))return 0u;
    sum=(unsigned)g->commander_pilot+g->commander_fighter+g->commander_trader+g->commander_engineer;
    if(sum!=selected_budget)return 0u;
    s->starting_budget=selected_budget;return 1u;
}
uint8_t st_ach_max_budget(uint16_t moon_wins) ST_ACH_BANKED {return (uint8_t)(20u+(moon_wins>=5u?5u:moon_wins));}
uint8_t st_ach_available_scenarios(const STAchievementState *s,uint16_t moon_wins) ST_ACH_BANKED {
    if(!moon_wins)return 0u;
    return (uint8_t)(s->discovered_core|(st_ach_has(s->profile,ST_ACH_EXPERIMENT)?ST_ACH_BONUS_NETWORK:0u));
}
uint8_t st_ach_discovery_offer(const STAchievementState *s,uint16_t moon_wins,uint32_t seed) ST_ACH_BANKED {
    uint8_t options[3],n=0u,i;
    if(!moon_wins)return 0u;
    for(i=0u;i<3u;i++)if(!(s->discovered_core&(1u<<i)))options[n++]=(uint8_t)(1u<<i);
    /* Once all scenarios are discovered, Hard+ remains replayable. */
    if(!n){options[0]=1u;options[1]=2u;options[2]=4u;n=3u;}
    seed^=UINT32_C(0x6d2b79f5);seed^=seed>>16;seed*=UINT32_C(0x7feb352d);seed^=seed>>15;
    return options[seed%n];
}
uint8_t st_ach_prepare_career(const STAchievementState *s,STAchievementState *out,
    uint16_t moon_wins,uint8_t mode,uint8_t scenario,uint8_t difficulty,uint8_t budget,uint32_t seed) ST_ACH_BANKED {
    STAchievementState candidate;
    /* Post-v1 menu policy only. Classic v1 ROM remains unrestricted. */
    if(difficulty>=ST_DIFFICULTIES || budget<20u || budget>st_ach_max_budget(moon_wins) ||
       mode>3u || (difficulty==4u && !moon_wins) || (mode && !moon_wins))return 0u;
    if(mode==1u && !(st_ach_available_scenarios(s,moon_wins)&scenario))return 0u;
    if(mode==2u && (!scenario || scenario!=st_ach_discovery_offer(s,moon_wins,seed)))return 0u;
    if(mode==3u && moon_wins<2u)return 0u;
    candidate=*s;
    st_ach_begin(&candidate);
    if(!st_ach_mode(&candidate,mode,scenario,difficulty))return 0u;
    *out=candidate;return 1u;
}
static void profile_award(STAchievementState *s,unsigned id){
    if(!st_ach_has(s->profile,id)){set(s->profile,id);set(s->new_this_career,id);check_completion(s);}
}
void st_ach_training_complete(STAchievementState *s) ST_ACH_BANKED {profile_award(s,ST_ACH_FLIGHT_SCHOOL);}
void st_ach_sync_progress(STAchievementState *s,uint16_t moon_wins) ST_ACH_BANKED {
    if(st_ach_max_budget(moon_wins)==25u)profile_award(s,ST_ACH_LEGEND);
}
void st_ach_ship(STAchievementState *s,uint8_t ship) ST_ACH_BANKED {
    if(ship>=ST_BUYABLE_SHIPS)return;
    s->purchased_models|=(uint16_t)(1u<<ship);
    s->career_models|=(uint16_t)(1u<<ship);
    st_ach_record(s,ST_ACH_SHIPWRIGHT);
    if(s->purchased_models==(1u<<ST_BUYABLE_SHIPS)-1u)profile_award(s,ST_ACH_FLEET);
}
#ifndef __SDCC
const char *st_ach_title(const uint8_t *profile,unsigned id){
    if(id>=ST_ACH_COUNT)return 0;
    return st_ach_catalog[id].hidden && !st_ach_has(profile,id)?"???":st_ach_catalog[id].title;
}
const char *st_ach_requirement(const uint8_t *profile,unsigned id){
    if(id>=ST_ACH_COUNT)return 0;
    return st_ach_catalog[id].hidden && !st_ach_has(profile,id)?"Hidden achievement":st_ach_catalog[id].requirement;
}
#endif
static uint8_t cargo_bit(uint8_t good){
    return good==ST_GOOD_BLASTERS?1u:good==ST_GOOD_CRYSTALS?2u:0u;
}
static uint8_t living_port(const STGame *g){
    return !g->game_over && g->hull && !g->encounter.active && !g->encounter.arrival_pending;
}
void st_ach_action_capture(STAchAction *a,const STGame *g,uint8_t action,uint8_t arg) ST_ACH_BANKED {
    uint8_t i,good;
    memset(a,0,sizeof(*a));a->action=action;a->arg=arg;
    a->credits=g->credits;a->current=g->current;a->port=living_port(g);a->had_debt=g->debt!=0u;
    for(i=0u;i<3u;i++){
        good=i==0u?ST_GOOD_BLASTERS:i==1u?ST_GOOD_CRYSTALS:arg;
        if(i==2u && (action!=ST_ACH_ACT_SELL || arg>=ST_GOODS))break;
        a->cargo[i]=g->cargo[good];a->basis[i]=g->cost_basis[good];
    }
    if(action==ST_ACH_ACT_WARP && arg<ST_SYSTEMS)a->wormhole=st_is_wormhole_route(&g->galaxy,g->current,arg)!=0u;
    if(action==ST_ACH_ACT_QUEST)a->event=st_campaign_event(g);
    if(action==ST_ACH_ACT_ENCOUNTER){
        a->pirate=g->encounter.active && g->encounter.kind==ST_ENC_PIRATE && g->encounter.session.phase==ST_ENC_ACTIVE;
        a->bounty=a->pirate && g->encounter.session.police_record>=-5 && g->credits<ST_MAX_CREDITS;
    }
}
static void cargo_transition(STAchievementState *s,const STAchAction *before,const STGame *after,
    uint8_t departed,uint8_t sold_good){
    uint8_t i,good,bit;
    if(after->game_over || !after->hull){s->cargo_proof=0u;return;}
    if(departed){
        s->cargo_proof=0u;
        if(!before->port || before->current==after->current)return;
    }else if(before->current!=after->current){s->cargo_proof=0u;return;}
    for(i=0u;i<2u;i++){
        good=i?ST_GOOD_CRYSTALS:ST_GOOD_BLASTERS;bit=cargo_bit(good);
        if(!before->cargo[i] || !after->cargo[good]){s->cargo_proof&=(uint8_t)~bit;continue;}
        if(before->cargo[i]==after->cargo[good] && before->basis[i]==after->cost_basis[good]){
            if(departed)s->cargo_proof|=bit;
        }else if(departed || sold_good!=good || !before->port || !living_port(after) ||
                 after->cargo[good]>=before->cargo[i] || after->cost_basis[good]>before->basis[i]){
            s->cargo_proof&=(uint8_t)~bit;
        }
    }
}
void st_ach_margin_add(STAchievementState *s,uint32_t proceeds,uint32_t cost) ST_ACH_BANKED {
    uint32_t old=s->margin_lo,hi=s->margin_hi;
    if(proceeds>=cost){
        s->margin_lo+=proceeds-cost;
        if(s->margin_lo<old)++s->margin_hi;
        if(!(hi&0x80000000UL) && (s->margin_hi&0x80000000UL)){
            s->margin_hi=0x7fffffffUL;s->margin_lo=UINT32_MAX;
        }
    }else{
        s->margin_lo-=cost-proceeds;
        if(s->margin_lo>old)--s->margin_hi;
        if((hi&0x80000000UL) && !(s->margin_hi&0x80000000UL)){
            s->margin_hi=0x80000000UL;s->margin_lo=0u;
        }
    }
}
uint16_t st_ach_margin_progress(const STAchievementState *s) ST_ACH_BANKED {
    if(s->margin_hi&0x80000000UL)return 0u;
    return s->margin_hi || s->margin_lo>=10000u?10000u:(uint16_t)s->margin_lo;
}
static void sale(STAchievementState *s,const STAchAction *before,const STGame *after,uint8_t good){
    uint32_t proceeds,cost;
    if(good>=ST_GOODS || !before->port || !living_port(after) || before->current!=after->current ||
       before->cargo[2]<=after->cargo[good] || before->basis[2]<after->cost_basis[good] || after->credits<before->credits)return;
    proceeds=after->credits-before->credits;cost=before->basis[2]-after->cost_basis[good];
    st_ach_margin_add(s,proceeds,cost);
    if(proceeds>cost){
        st_ach_record(s,ST_ACH_PROFIT);
        if(s->cargo_proof&cargo_bit(good))st_ach_record(s,ST_ACH_SMUGGLER);
    }
    if(st_ach_margin_progress(s)==10000u)st_ach_record(s,ST_ACH_MERCHANT);
}
void st_ach_quest(STAchievementState *s,uint8_t event) ST_ACH_BANKED {
    switch(event){
    case ST_EVENT_MEDICINE_DELIVERY:st_ach_record(s,ST_ACH_MEDICINE);break;
    case ST_EVENT_ARTIFACT_DELIVERY:st_ach_record(s,ST_ACH_ARTIFACT);break;
    case ST_EVENT_TRIBBLE_SELL:st_ach_record(s,ST_ACH_TRIBBLE_DEAL);break;
    case ST_EVENT_LOTTERY:st_ach_record(s,ST_ACH_LOTTERY);break;
    default:break;
    }
}
static void encounter(STAchievementState *s,const STAchAction *before,uint8_t outcome,const STEncounterEvidence *evidence){
    /* Rare captains and simultaneous destruction can be absent from the
     * original displayed kill counter. Observe the accepted combat round. */
    if(outcome==ST_ENC_OUTCOME_WON || (evidence && evidence->opponent_destroyed))s->opponent_destroyed=1u;
    switch(outcome){
    case ST_ENC_OUTCOME_WON:
        /* Actual victorious ordinary pirate outcome. Do not confuse the
         * original aggregate kills with pirates, or infer bounty eligibility
         * from the record AFTER the kill's +1 change. A noncriminal pirate
         * kill pays a positive bounty before any arrival maintenance, unless
         * credits were already at the cap. */
        if(before->pirate){
            if(s->pirate_victories<UINT16_MAX)++s->pirate_victories;
            if(s->pirate_victories>=25u)st_ach_record(s,ST_ACH_ACE);
            if(before->bounty)
                st_ach_record(s,ST_ACH_FIRST_BOUNTY);
        }
        break;
    case ST_ENC_OUTCOME_ARRESTED:
    case ST_ENC_OUTCOME_DESTROYED:s->pending_wormhole=0u;s->cargo_proof=0u;break;
    case ST_ENC_OUTCOME_SEIZED:s->cargo_proof=0u;break;
    case ST_ENC_OUTCOME_ESCAPED:
        if(evidence && evidence->hostile_escape && evidence->escape_hull && evidence->escape_max_hull &&
           (uint32_t)evidence->escape_hull*100u<=(uint32_t)evidence->escape_max_hull*15u)
            st_ach_record(s,ST_ACH_CLOSE_CALL);
        break;
    case ST_ENC_OUTCOME_RESCUED:s->pending_wormhole=0u;s->cargo_proof=0u;st_ach_record(s,ST_ACH_SECOND_CHANCE);break;
    case ST_ENC_OUTCOME_BOARDED:st_ach_record(s,ST_ACH_BOARD);break;
    case ST_ENC_OUTCOME_TRAINED:st_ach_record(s,ST_ACH_CAPTAIN_TRAINING);break;
    case ST_ENC_OUTCOME_TONIC_GOOD:st_ach_record(s,ST_ACH_GOOD_TONIC);break;
    case ST_ENC_OUTCOME_TONIC_OLD:st_ach_record(s,ST_ACH_OLD_TONIC);break;
    default:break;
    }
}
void st_ach_action_commit(STAchievementState *s,const STAchAction *a,const STGame *g,
                          uint8_t accepted,uint8_t outcome,const STEncounterEvidence *evidence) ST_ACH_BANKED {
    uint8_t op=a->action;
    if(!accepted)return;
    if(op==ST_ACH_ACT_BUY || op==ST_ACH_ACT_SELL)st_ach_record(s,ST_ACH_OPEN_BUSINESS);
    if(op==ST_ACH_ACT_SELL)sale(s,a,g,a->arg);
    cargo_transition(s,a,g,op==ST_ACH_ACT_WARP || op==ST_ACH_ACT_JUMP,op==ST_ACH_ACT_SELL?a->arg:ST_GOODS);
    switch(op){
    case ST_ACH_ACT_EQUIP:st_ach_record(s,ST_ACH_UPGRADE);break;
    case ST_ACH_ACT_SHIP:st_ach_ship(s,g->ship_type);break;
    case ST_ACH_ACT_WARP:s->pending_wormhole=a->wormhole;break;
    case ST_ACH_ACT_JUMP:st_ach_record(s,ST_ACH_SINGULARITY);break;
    case ST_ACH_ACT_POD:st_ach_record(s,ST_ACH_POD);break;
    case ST_ACH_ACT_NEWS:st_ach_record(s,ST_ACH_NEWS);break;
    case ST_ACH_ACT_REPAY:if(a->had_debt && !g->debt)st_ach_record(s,ST_ACH_DEBT_FREE);break;
    case ST_ACH_ACT_QUEST:st_ach_quest(s,a->event);break;
    case ST_ACH_ACT_ENCOUNTER:encounter(s,a,outcome,evidence);break;
    default:break;
    }
    st_ach_observe(s,g);
}
#ifndef __SDCC
/* Narrow fixture entry points exercise the same internals without awarding unrelated goals. */
void st_ach_sale(STAchievementState *s,const STGame *before,const STGame *after,uint8_t good){STAchAction a;st_ach_action_capture(&a,before,ST_ACH_ACT_SELL,good);sale(s,&a,after,good);}
void st_ach_cargo_transition(STAchievementState *s,const STGame *before,const STGame *after,uint8_t departed,uint8_t sold_good){STAchAction a;st_ach_action_capture(&a,before,ST_ACH_ACT_OTHER,0u);cargo_transition(s,&a,after,departed,sold_good);}
void st_ach_encounter(STAchievementState *s,const STGame *before,uint8_t outcome,const STEncounterEvidence *evidence){STAchAction a;st_ach_action_capture(&a,before,ST_ACH_ACT_ENCOUNTER,0u);encounter(s,&a,outcome,evidence);}
#endif
static uint8_t fully_equipped(const STGame *g){
    const STShipType *t=&st_shiptypes[g->ship_type];
    unsigned i;
    if(!t->shield_slots)return 0;
    for(i=0;i<t->weapon_slots;i++)if(g->weapon[i]<0)return 0;
    for(i=0;i<t->shield_slots;i++)if(g->shield[i]<0)return 0;
    for(i=0;i<t->gadget_slots;i++)if(g->gadget[i]<0)return 0;
    return 1;
}
void st_ach_observe(STAchievementState *s,const STGame *g) ST_ACH_BANKED {
    unsigned i,worlds=0;
    int32_t worth;
    if(g->kills)s->opponent_destroyed=1u;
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
    /* A meltdown resolves at arrival, possibly after an ordinary contact.
     * Only a pod leaves the captain alive. Neither outcome finishes a gate
     * voyage, even though the fatal result preserves the old hull value. */
    if(g->cargo_quests.notice==ST_CARGO_NOTICE_MELTDOWN){
        s->pending_wormhole=0u;s->cargo_proof=0u;
        if(living_port(g))st_ach_record(s,ST_ACH_SECOND_CHANCE);
    }
    if(g->cargo_quests.notice==ST_CARGO_NOTICE_OG)st_ach_record(s,ST_ACH_OG);
    if(g->hull && !g->encounter.active && !g->encounter.arrival_pending &&
       (g->game_over==0u || g->game_over==ST_CAREER_CHARTERED || g->game_over==ST_CAREER_RETIRED)){
        if(s->pending_wormhole){st_ach_record(s,ST_ACH_WORMHOLE);s->pending_wormhole=0u;}
        /* visited is marked before arrival; never award in-flight. */
        for(i=0;i<ST_SYSTEMS;i++)if(g->visited[i>>3]&(1u<<(i&7u)))++worlds;
        if(worlds>=2u)st_ach_record(s,ST_ACH_FIRST_FLIGHT);
        if(worlds>=30u)st_ach_record(s,ST_ACH_EXPLORER);
        if(worlds==ST_SYSTEMS)st_ach_record(s,ST_ACH_CARTOGRAPHER);
        worth=st_career_worth(g);
        if(worth>=100000L)st_ach_record(s,ST_ACH_TYCOON);
        if(worth>=1000000L)st_ach_record(s,ST_ACH_MILLIONAIRE);
        if(fully_equipped(g))st_ach_record(s,ST_ACH_WELL_EQUIPPED);
    }
#ifdef ST_ACHIEVEMENT_REVIEW
    /* Discovery and event badges remain live, original clear badges do not. */
    if(g->frontier.charter)return;
#endif
    if(g->game_over==ST_CAREER_CHARTERED && g->campaign.moon_bought &&
       g->current==ST_EVENT_UTOPIA && g->difficulty<ST_DIFFICULTIES){
        if(s->starting_budget && !(s->career_models & ~3u))st_ach_record(s,ST_ACH_LOW_COST_MOON);
        st_ach_record(s,ST_ACH_FIRST_MOON);
        /* Only a known, committed start proves a whole-career challenge.
         * Skill training and tonics may change the live skill sum later. */
        if(s->starting_budget && g->hull && !g->encounter.active && !g->encounter.arrival_pending &&
           (!s->mode || (s->mode<=3u && s->mode_difficulty==g->difficulty))){
            if(!s->opponent_destroyed)st_ach_record(s,ST_ACH_PEACEFUL);
            if(!s->mode && g->difficulty==4u && s->starting_budget==20u)st_ach_record(s,ST_ACH_PURIST);
        }
        /* The ending API and actual day count prove a speed victory. Do not
         * award experimental diagnostic rules or inconsistent mode metadata. */
        if(g->days<=ST_ACH_MOONSHOT_DAYS &&
           (!s->mode || (s->mode<=3u && s->mode_difficulty==g->difficulty)))
            st_ach_record(s,ST_ACH_QUICK_MOON);
        if(s->mode){
            if(s->mode_difficulty!=g->difficulty || s->mode==4u)return;
            if(s->mode==2u)st_ach_record(s,ST_ACH_HARD_PLUS);
            if(s->mode==3u)st_ach_record(s,ST_ACH_IMPOSSIBLE_PLUS);
            if(s->mode==3u)return; /* standalone ultimate, not a core scenario clear */
            for(i=0u;i<4u;i++)if(s->modifier_mask==(1u<<i)){
                st_ach_record(s,ST_ACH_WARZONE+i);
                if(s->scenario_best[i]<=g->difficulty)s->scenario_best[i]=(uint8_t)(g->difficulty+1u);
            }
            for(i=ST_ACH_WARZONE;i<=ST_ACH_POLICE_STATE;i++)if(!st_ach_has(s->profile,i))return;
            profile_award(s,ST_ACH_ALL_MODIFIERS);
            return;
        }
        st_ach_record(s,ST_ACH_MOON_BEGINNER+g->difficulty);
        for(i=ST_ACH_MOON_BEGINNER;i<=ST_ACH_MOON_IMPOSSIBLE;i++)
            if(!st_ach_has(s->profile,i))return;
        profile_award(s,ST_ACH_ALL_DIFFICULTIES);
    }
}
void st_ach_story(const STAchievementState *s,const STGame *g,STAchievementStory *out) ST_ACH_BANKED {
    unsigned i;
    memset(out,0,sizeof(*out));
    if(g->game_over!=ST_CAREER_DEFEAT && !(g->game_over==ST_CAREER_CHARTERED &&
        g->campaign.moon_bought && g->current==ST_EVENT_UTOPIA))return;
    if(!st_career_copy_name(out->name,g->commander_name))return;
    out->ending=g->game_over;
    for(i=0;i<ST_ACH_COUNT;i++){
        if(st_ach_catalog[i].story && st_ach_has(s->career,i)){
            set(out->facts,i);
            if(st_ach_has(s->new_this_career,i))set(out->new_facts,i);
        }
    }
}

uint8_t st_ach_state_valid(const STAchievementState *s) ST_ACH_BANKED {
    unsigned i,goal,earned;
    earned=st_ach_completion_progress(s,&goal);
    if(st_ach_has(s->profile,ST_ACH_COMPLETIONIST)!=(earned==goal))return 0u;
    if(!s->mode && s->starting_budget<=20u &&
       (s->assignment.jumps || s->assignment.phase==ST_LEGACY_EXPIRED))return 0u;
    if(!valid_mode(s->mode,s->modifier_mask,s->mode_difficulty) || !st_legacy_assignment_valid(&s->assignment) || s->pending_wormhole>1u || s->cargo_proof>3u ||
       (s->starting_budget && (s->starting_budget<20u || s->starting_budget>25u)) || s->opponent_destroyed>1u ||
       (s->purchased_models & ~((1u<<ST_BUYABLE_SHIPS)-1u)) ||
       (s->career_models & ~s->purchased_models) || (s->discovered_core & ~ST_ACH_CORE_SCENARIOS))return 0u;
    for(i=0u;i<4u;i++)if(s->scenario_best[i]>ST_DIFFICULTIES ||
        (s->scenario_best[i] && !st_ach_has(s->profile,ST_ACH_WARZONE+i)) ||
        (i<3u && s->scenario_best[i] && !(s->discovered_core&(1u<<i))))return 0u;
    for(i=0u;i<ST_ACH_MASK_BYTES*8u;i++){
        unsigned bit=1u<<(i&7u);
        uint8_t p=s->profile[i>>3]&bit,c=s->career[i>>3]&bit,n=s->new_this_career[i>>3]&bit;
        uint8_t ack=s->acknowledged[i>>3]&bit;
        if(!(p || c || n || ack))continue;
        if(i>=ST_ACH_COUNT || !p)return 0u;
        if(profile_only(i)){if(c)return 0u;}
        else if(n && !c)return 0u;
    }
    return 1u;
}
uint8_t st_ach_equal(const STAchievementState *a,const STAchievementState *b) ST_ACH_BANKED {
    return !memcmp(a->profile,b->profile,ST_ACH_MASK_BYTES) &&
           !memcmp(a->career,b->career,ST_ACH_MASK_BYTES) &&
           !memcmp(a->new_this_career,b->new_this_career,ST_ACH_MASK_BYTES) &&
           a->margin_lo==b->margin_lo && a->margin_hi==b->margin_hi && a->purchased_models==b->purchased_models &&
           a->career_models==b->career_models && a->pirate_victories==b->pirate_victories &&
           a->pending_wormhole==b->pending_wormhole && a->mode==b->mode &&
           a->modifier_mask==b->modifier_mask && a->mode_difficulty==b->mode_difficulty &&
           a->cargo_proof==b->cargo_proof && a->starting_budget==b->starting_budget && a->opponent_destroyed==b->opponent_destroyed && a->discovered_core==b->discovered_core && !memcmp(a->scenario_best,b->scenario_best,4u) &&
           !memcmp(a->acknowledged,b->acknowledged,ST_ACH_MASK_BYTES) &&
           !memcmp(&a->assignment,&b->assignment,sizeof(a->assignment));
}
void st_ach_encode(volatile uint8_t *dst,const STAchievementState *s) ST_ACH_BANKED {
    unsigned i;
    for(i=0u;i<ST_ACH_MASK_BYTES;i++){
        dst[i]=s->profile[i];dst[ST_ACH_MASK_BYTES+i]=s->career[i];
        dst[2u*ST_ACH_MASK_BYTES+i]=s->new_this_career[i];
    }
    dst+=3u*ST_ACH_MASK_BYTES;
    for(i=0u;i<4u;i++){dst[i]=(uint8_t)(s->margin_lo>>(i*8u));dst[4u+i]=(uint8_t)(s->margin_hi>>(i*8u));}
    dst[8]=(uint8_t)s->purchased_models;dst[9]=(uint8_t)(s->purchased_models>>8);
    dst[10]=(uint8_t)s->career_models;dst[11]=(uint8_t)(s->career_models>>8);
    dst[12]=(uint8_t)s->pirate_victories;dst[13]=(uint8_t)(s->pirate_victories>>8);
    dst[14]=s->pending_wormhole;dst+=15u;
    for(i=0u;i<ST_ACH_MASK_BYTES;i++)dst[i]=s->acknowledged[i];
    dst+=ST_ACH_MASK_BYTES;
    for(i=0u;i<=ST_SCORE_MAX_NAME;i++)dst[i]=(uint8_t)s->assignment.name[i];
    dst+=ST_SCORE_MAX_NAME+1u;
    dst[0]=s->assignment.fact;dst[1]=s->assignment.ending;
    dst[2]=s->assignment.origin;dst[3]=s->assignment.target;
    /* Keep the dispatch in its original six bytes. Bit 0 means read.
     * Bits 1..2 count successful departures, including singularities. */
    dst[4]=s->assignment.phase;
    dst[5]=(uint8_t)(s->assignment.read|(s->assignment.jumps<<1));
    dst[6]=s->mode;dst[7]=s->modifier_mask;dst[8]=s->mode_difficulty;
    dst[9]=s->discovered_core;for(i=0u;i<4u;i++)dst[10u+i]=s->scenario_best[i];
    dst[14]=s->cargo_proof;dst[15]=s->starting_budget;dst[16]=s->opponent_destroyed;
}
uint8_t st_ach_decode(STAchievementState *s,const volatile uint8_t *src) ST_ACH_BANKED {
    unsigned i;
    memset(s,0,sizeof(*s));
    for(i=0u;i<ST_ACH_MASK_BYTES;i++){
        s->profile[i]=src[i];s->career[i]=src[ST_ACH_MASK_BYTES+i];
        s->new_this_career[i]=src[2u*ST_ACH_MASK_BYTES+i];
    }
    src+=3u*ST_ACH_MASK_BYTES;
    for(i=0u;i<4u;i++){s->margin_lo|=(uint32_t)src[i]<<(i*8u);s->margin_hi|=(uint32_t)src[4u+i]<<(i*8u);}
    s->purchased_models=(uint16_t)(src[8]|((uint16_t)src[9]<<8));
    s->career_models=(uint16_t)(src[10]|((uint16_t)src[11]<<8));
    s->pirate_victories=(uint16_t)(src[12]|((uint16_t)src[13]<<8));
    s->pending_wormhole=src[14];src+=15u;
    for(i=0u;i<ST_ACH_MASK_BYTES;i++)s->acknowledged[i]=src[i];
    src+=ST_ACH_MASK_BYTES;
    for(i=0u;i<=ST_SCORE_MAX_NAME;i++)s->assignment.name[i]=(char)src[i];
    src+=ST_SCORE_MAX_NAME+1u;
    s->assignment.fact=src[0];s->assignment.ending=src[1];
    s->assignment.origin=src[2];s->assignment.target=src[3];
    s->assignment.phase=src[4];s->assignment.read=src[5]&1u;s->assignment.jumps=src[5]>>1;
    s->mode=src[6];s->modifier_mask=src[7];s->mode_difficulty=src[8];
    s->discovered_core=src[9];for(i=0u;i<4u;i++)s->scenario_best[i]=src[10u+i];
    s->cargo_proof=src[14];s->starting_budget=src[15];s->opponent_destroyed=src[16];
    if(!st_ach_state_valid(s)){memset(s,0,sizeof(*s));return 0u;}
    return 1u;
}
uint8_t st_ach_story_valid(const STAchievementStory *story) ST_ACH_BANKED {
    unsigned i;
    if(!st_career_name_valid(story->name) ||
       (story->ending!=ST_CAREER_CHARTERED && story->ending!=ST_CAREER_DEFEAT))return 0u;
    for(i=0u;i<ST_ACH_MASK_BYTES*8u;i++){
        unsigned bit=1u<<(i&7u);
        uint8_t f=story->facts[i>>3]&bit,n=story->new_facts[i>>3]&bit;
        if(!(f || n))continue;
        if(!f || i>=ST_ACH_COUNT || !st_ach_catalog[i].story)return 0u;
    }
    return 1u;
}

uint8_t st_legacy_assignment_valid(const STLegacyAssignment *q) ST_ACH_BANKED {
    unsigned i;
    if(q->jumps>ST_LEGACY_JUMPS || (q->phase<=ST_LEGACY_OFFER && q->jumps))return 0u;
    if(q->phase==ST_LEGACY_NONE){
        for(i=0u;i<=ST_SCORE_MAX_NAME;i++)if(q->name[i])return 0u;
        return !q->fact && !q->ending && !q->origin && !q->target && !q->read;
    }
    return q->phase<=ST_LEGACY_EXPIRED && q->read<=1u &&
        (q->phase==ST_LEGACY_OFFER || q->read) &&
        st_career_name_valid(q->name) &&
        q->fact<ST_ACH_COUNT &&
        st_ach_catalog[q->fact].story &&
        (q->ending==ST_CAREER_CHARTERED || q->ending==ST_CAREER_DEFEAT) &&
        q->origin<ST_SYSTEMS && q->target<ST_SYSTEMS && q->origin!=q->target;
}
