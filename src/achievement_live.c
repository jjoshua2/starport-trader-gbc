/* Live selected-profile state and accepted real-command evidence.
 * Auto combat is explicitly staged until the controller reveals it.
 * GPL-2.0-or-later */
#ifdef ST_ACHIEVEMENT_REVIEW
#ifdef __SDCC
#pragma bank 84
#endif
#include <string.h>
#include <gb/gb.h>
#include "achievement_live.h"
#include "sram_gb.h"
#include "audio.h"
#include "campaign.h"
#include "career.h"
#include "news.h"
#include "recovery.h"
#include "trade_screen.h"
#include "achievement_legacy.h"
#include "map_projection.h"
#include "cargo_quests.h"
#include "experiment.h"
#include "scenario_rules.h"
static STAchievementState live;
/* The last successfully published record (plus the independent training
 * journal). Never celebrate a live-only award after a failed save. */
static uint8_t durable[ST_ACH_MASK_BYTES];
static uint8_t live_slot=ST_SAVE_CAREERS;
static STAchAction prepared_action;
static STEncounterEvidence prepared_evidence;
static uint8_t prepared_slot,prepared_result,prepared;
static void commit(const STAchAction *a,STGame *g,uint8_t accepted,uint8_t outcome,const STEncounterEvidence *ev){
    if(live_slot==st_sram_selected_slot()){
        st_ach_action_commit(&live,a,g,accepted,outcome,ev);
        if(accepted && (a->action==ST_ACH_ACT_WARP || a->action==ST_ACH_ACT_JUMP ||
                        a->action==ST_ACH_ACT_ENCOUNTER))
            st_legacy_progress(&live,g,a->action!=ST_ACH_ACT_ENCOUNTER);
    }
}
uint8_t st_ach_live_load(STGame *g) ST_ACH_BANKED {
    uint8_t result;
    prepared=0u;result=st_sram_load_achievement_profile(g,&live);
    live_slot=result?st_sram_selected_slot():ST_SAVE_CAREERS;
    if(result)memcpy(durable,live.profile,sizeof(durable));
    else memset(durable,0,sizeof(durable));
    return result;
}
void st_ach_live_start(const STGame *g) ST_ACH_BANKED {
    /* The existing replacement path has already attempted semantic recovery.
     * Preserve lifetime data, not any prior captain's career evidence. */
    st_sram_read_achievements(&live);
    st_ach_begin(&live);
    memset(durable,0,sizeof(durable));
    live_slot=st_sram_selected_slot();prepared=0u;
    /* Actual new commander uses the original 20-point allocation. */
    (void)st_ach_capture_start(&live,g,20u);
    (void)st_sram_offer_legacy(live_slot,&live,g);
}
static uint8_t setup_choices(const STAchievementState *saved,uint16_t wins){
    if(!wins)return 1u;
    return (uint8_t)(3u|(wins>=2u?4u:0u)|(st_ach_available_scenarios(saved,wins)<<3));
}
uint8_t st_ach_live_setup_options(uint8_t *max_difficulty,uint8_t *choices) ST_ACH_BANKED {
    STProfileProgress progress;
    uint16_t wins=0u;
    if(st_sram_load_progress(&progress))wins=progress.moon_victories;
    *max_difficulty=wins?4u:3u;
    if(choices){
        STAchievementState saved;
        if(wins)(void)st_sram_read_achievements(&saved);
        *choices=setup_choices(&saved,wins);
    }
    return st_ach_max_budget(wins);
}
uint8_t st_ach_live_budget(uint8_t *max_difficulty) ST_ACH_BANKED {
    return st_ach_live_setup_options(max_difficulty,0);
}
uint8_t st_ach_setup_next(uint8_t choices,uint8_t current,uint8_t right) ST_ACH_BANKED {
    uint8_t i;
    if(current>=ST_SETUP_CHOICE_COUNT)current=0u;
    for(i=0u;i<ST_SETUP_CHOICE_COUNT;i++){
        if(right){if(++current==ST_SETUP_CHOICE_COUNT)current=0u;}
        else current=current?current-1u:ST_SETUP_CHOICE_COUNT-1u;
        if(choices&(1u<<current))return current;
    }
    return 0u;
}
uint8_t st_ach_live_setup_preview(uint8_t choice,uint32_t seed,uint8_t *scenario) ST_ACH_BANKED {
    STProfileProgress progress;
    STAchievementState saved;
    uint16_t wins=0u;
    if(!scenario || choice>=ST_SETUP_CHOICE_COUNT)return 0u;
    if(st_sram_load_progress(&progress))wins=progress.moon_victories;
    if(wins)(void)st_sram_read_achievements(&saved);
    if(!(setup_choices(&saved,wins)&(1u<<choice)))return 0u;
    *scenario=choice==ST_SETUP_HARD_PLUS?st_ach_discovery_offer(&saved,wins,seed):
              choice>=ST_SETUP_WARZONE?(uint8_t)(1u<<(choice-ST_SETUP_WARZONE)):0u;
    return 1u;
}
uint8_t st_ach_live_create(STGame *g,uint32_t seed,uint8_t difficulty,const uint8_t skills[4],const char *name) ST_ACH_BANKED {
    return st_ach_live_create_mode(g,seed,difficulty,skills,name,0u,0u);
}
uint8_t st_ach_live_create_mode(STGame *g,uint32_t seed,uint8_t difficulty,const uint8_t skills[4],const char *name,uint8_t mode,uint8_t scenario) ST_ACH_BANKED {
    STAchievementState prior,candidate;
    STProfileProgress progress;
    uint16_t wins=0u;
    uint8_t i,slot=st_sram_selected_slot(),budget=0u;
    if(!g || !skills || !name || !st_career_name_valid(name))return 0u;
    for(i=0u;i<4u;i++){if(skills[i]<1u || skills[i]>10u)return 0u;budget+=skills[i];}
    if(st_sram_load_progress(&progress))wins=progress.moon_victories;
    (void)st_sram_read_achievements(&prior);
    if(mode==2u && !scenario)scenario=st_ach_discovery_offer(&prior,wins,seed);
    if(!st_ach_prepare_career(&prior,&candidate,wins,mode,scenario,difficulty,budget,seed))return 0u;
    if(!st_game_new_commander_scenario(g,seed,difficulty,skills[0],skills[1],skills[2],skills[3],budget,
        st_scenario_engine_rule(candidate.mode,candidate.modifier_mask)))return 0u;
    if(!st_career_copy_name(g->commander_name,name) || !st_ach_capture_start(&candidate,g,budget))return 0u;
    live=candidate;live_slot=slot;prepared=0u;
    memset(durable,0,sizeof(durable));
    (void)st_sram_offer_legacy(slot,&live,g);
    return 1u;
}
uint8_t st_ach_live_finish(STGame *g,STHighScores *scores,uint8_t ending) ST_ACH_BANKED {
    if(live_slot!=st_sram_selected_slot() || prepared)return 0u;
    /* Assisted and scenario careers must never displace classic scores.
     * The CRC writer independently publishes the NG+ result on first save. */
    if(g->frontier.charter || live.mode || live.starting_budget!=20u){
        STHighScores ignored;
        st_scores_clear(&ignored);
        if(!st_career_finish(g,&ignored,ending))return 0u;
        if(g->frontier.charter){
            STFrontierRecord *r=&g->frontier.record;
            uint8_t i=g->frontier.charter-1u;
            int32_t points=st_career_points(g);
            if(!(r->results&(1u<<i)) || points>r->best[i])r->best[i]=points;
            r->results|=1u<<i;
        }
        if(live.assignment.phase==ST_LEGACY_ACCEPTED || live.assignment.phase==ST_LEGACY_REPORT)
            live.assignment.phase=ST_LEGACY_EXPIRED;
        return 1u;
    }
    return st_career_finish(g,scores,ending);
}
uint8_t st_ach_live_save(const STGame *g,const STHighScores *scores) ST_ACH_BANKED {
    uint8_t result;
    if(!g || prepared || live_slot!=st_sram_selected_slot())return 0u;
    /* Authoritative completed endings and passive port milestones are
     * observed before the atomic career+achievement publication. */
    st_ach_observe(&live,g);
    result=st_sram_save_achievement_profile(live_slot,g,scores,&live);
    if(result)memcpy(durable,live.profile,sizeof(durable));
    return result;
}
uint8_t st_ach_live_trade(STGame *g,uint8_t good,uint16_t quantity,uint8_t sell) ST_ACH_BANKED {
    STAchAction evidence;
    uint8_t result;
    st_ach_action_capture(&evidence,g,sell?ST_ACH_ACT_SELL:ST_ACH_ACT_BUY,good);
    result=sell?st_game_sell(g,good,quantity):st_game_buy(g,good,quantity);
    commit(&evidence,g,result==ST_TRADE_OK,0u,0);
    return result;
}
uint8_t st_ach_live_travel(STGame *g,uint8_t target,uint8_t jump,uint8_t dismiss) ST_ACH_BANKED {
    STAchAction a;uint8_t result;
    st_ach_action_capture(&a,g,jump?ST_ACH_ACT_JUMP:ST_ACH_ACT_WARP,target);
    result=dismiss?st_game_travel_dismiss_wild(g,target,jump):jump?st_game_singularity(g,target):st_game_travel(g,target);
    commit(&a,g,result==ST_TRADE_OK,0u,0);return result;
}
uint8_t st_ach_live_ship(STGame *g,uint8_t ship,uint8_t keep) ST_ACH_BANKED {
    STAchAction a;uint8_t result;
    st_ach_action_capture(&a,g,ST_ACH_ACT_SHIP,ship);result=st_game_purchase_ship_selected(g,ship,keep);
    commit(&a,g,result==ST_TRADE_OK,0u,0);return result;
}
uint8_t st_ach_live_equip(STGame *g,uint8_t category,uint8_t item) ST_ACH_BANKED {
    STAchAction a;uint8_t result;
    st_ach_action_capture(&a,g,ST_ACH_ACT_EQUIP,item);result=st_game_buy_equipment(g,category,item);
    commit(&a,g,result==ST_TRADE_OK,0u,0);return result;
}
uint8_t st_ach_live_dump(STGame *g,uint8_t good,uint16_t quantity) ST_ACH_BANKED {
    STAchAction a;uint8_t result;
    st_ach_action_capture(&a,g,ST_ACH_ACT_OTHER,good);result=st_game_dump(g,good,quantity);
    commit(&a,g,result==ST_TRADE_OK,0u,0);return result;
}
uint8_t st_ach_live_pod(STGame *g) ST_ACH_BANKED {
    STAchAction a;uint8_t result;
    st_ach_action_capture(&a,g,ST_ACH_ACT_POD,0u);result=st_recovery_buy_pod(g);
    commit(&a,g,result==ST_TRADE_OK,0u,0);return result;
}
uint8_t st_ach_live_news(STGame *g) ST_ACH_BANKED {
    STAchAction a;uint8_t result,paid=g->news_paid;
    st_ach_action_capture(&a,g,ST_ACH_ACT_NEWS,0u);result=st_news_buy(g);
    commit(&a,g,result==ST_TRADE_OK && !paid && g->news_paid,0u,0);return result;
}
uint8_t st_ach_live_quest(STGame *g) ST_ACH_BANKED {
    STAchAction a;uint8_t result;
    st_ach_action_capture(&a,g,ST_ACH_ACT_QUEST,0u);result=st_campaign_accept(g);
    commit(&a,g,result==ST_TRADE_OK,0u,0);return result;
}
uint32_t st_ach_live_repay(STGame *g,uint32_t amount) ST_ACH_BANKED {
    STAchAction a;uint32_t result;
    st_ach_action_capture(&a,g,ST_ACH_ACT_REPAY,0u);result=st_game_repay(g,amount);
    commit(&a,g,result!=0u,0u,0);return result;
}
uint8_t st_ach_live_prepare_encounter(STGame *g,uint8_t action) ST_ACH_BANKED {
    st_ach_action_capture(&prepared_action,g,ST_ACH_ACT_ENCOUNTER,0u);
    prepared_slot=live_slot;
    prepared_result=st_game_encounter_action_evidence(g,action,&prepared_evidence);
    prepared=1u;return prepared_result;
}
void st_ach_live_commit_encounter(STGame *g) ST_ACH_BANKED {
    if(!prepared)return;
    prepared=0u;
    if(prepared_slot==live_slot)commit(&prepared_action,g,prepared_result!=ST_ENC_OUTCOME_INVALID,prepared_result,&prepared_evidence);
}
void st_ach_live_cancel_encounter(void) ST_ACH_BANKED {prepared=0u;}
uint8_t st_ach_live_encounter(STGame *g,uint8_t action) ST_ACH_BANKED {
    uint8_t result=st_ach_live_prepare_encounter(g,action);
    st_ach_live_commit_encounter(g);return result;
}
uint8_t st_ach_live_orbit_trade(STGame *g,uint8_t action,uint8_t good,uint16_t quantity) ST_ACH_BANKED {
    STAchAction a;uint8_t result;
    st_ach_action_capture(&a,g,ST_ACH_ACT_ENCOUNTER,0u);result=st_game_encounter_trade_amount(g,action,good,quantity);
    commit(&a,g,result!=ST_ENC_OUTCOME_INVALID,result,0);return result;
}
uint8_t st_ach_live_jettison(STGame *g,uint8_t good,uint16_t quantity) ST_ACH_BANKED {
    STAchAction a;uint8_t result;
    st_ach_action_capture(&a,g,ST_ACH_ACT_ENCOUNTER,0u);result=st_game_encounter_jettison(g,good,quantity);
    commit(&a,g,result!=ST_ENC_OUTCOME_INVALID,result,0);return result;
}
uint8_t st_ach_live_plunder(STGame *g,uint8_t good,uint16_t quantity) ST_ACH_BANKED {
    STAchAction a;uint8_t result;
    st_ach_action_capture(&a,g,ST_ACH_ACT_ENCOUNTER,0u);result=st_game_encounter_plunder(g,good,quantity);
    commit(&a,g,result!=ST_ENC_OUTCOME_INVALID,result,0);return result;
}
static uint8_t legacy_safe(const STGame *g){
    return g && live_slot==st_sram_selected_slot() && !prepared && g->hull && !g->game_over && !g->encounter.active && !g->encounter.arrival_pending;
}
uint8_t st_front_legacy_busy(void) ST_ACH_BANKED {
    return live.assignment.phase==ST_LEGACY_ACCEPTED || live.assignment.phase==ST_LEGACY_REPORT;
}
uint8_t st_ach_live_legacy_target(const STGame *g,uint8_t *report) ST_ACH_BANKED {
    if(!legacy_safe(g) || !live.assignment.read)return ST_SYSTEMS;
    return st_legacy_target(&live.assignment,report);
}
uint8_t st_ach_live_legacy_available(const STGame *g,uint8_t from_news) ST_ACH_BANKED {
    if(!legacy_safe(g) || !live.assignment.phase)return 0u;
    if(!from_news)return live.assignment.read;
    if(!g->news_paid)return 0u;
    if(st_legacy_paid(&live) && (live.assignment.phase==ST_LEGACY_DONE ||
       live.assignment.phase==ST_LEGACY_EXPIRED))return 1u;
    return g->current==live.assignment.origin;
}
uint8_t st_ach_live_legacy_open(const STGame *g,uint8_t from_news) ST_ACH_BANKED {
    if(!st_ach_live_legacy_available(g,from_news))return 0u;
    return from_news?st_legacy_read(&live,g):0u;
}
uint8_t st_ach_live_legacy_view(const STGame *g,STLegacyAssignment *out) ST_ACH_BANKED {
    memset(out,0,sizeof(*out));
    if(!legacy_safe(g) || !live.assignment.read)return 0u;
    *out=live.assignment;return out->phase;
}
uint8_t st_ach_live_legacy_paid(void) ST_ACH_BANKED {
    return st_legacy_paid(&live);
}
uint8_t st_ach_live_legacy_blocked(const STGame *g) ST_ACH_BANKED {
    uint8_t worlds[ST_MAP_QUEST_MAX],n;
    if(!st_legacy_paid(&live) || live.assignment.phase!=ST_LEGACY_OFFER)return 0u;
    /* The offer may be read long after creation. Recheck both endpoints
     * against current Palm objectives before starting the clock. */
    if((g->campaign_extra.invasion && g->campaign_extra.invasion<ST_INVASION_FAILED) ||
       st_reactor_active(g) || st_experiment_open(g))return 1u;
    n=st_map_quest_targets(g,worlds);
    while(n){
        uint8_t world=worlds[--n];
        if(world==live.assignment.target || world==live.assignment.origin)return 1u;
    }
    return 0u;
}
uint8_t st_ach_live_legacy_result(void) ST_ACH_BANKED {
    if(live_slot!=st_sram_selected_slot() || !st_legacy_paid(&live))return 0u;
    return live.assignment.phase;
}
uint8_t st_ach_live_legacy_action(STGame *g) ST_ACH_BANKED {
    if(!legacy_safe(g))return 0u;
    if(live.assignment.phase==ST_LEGACY_OFFER){
        if(st_ach_live_legacy_blocked(g))return 0u;
        return st_legacy_accept(&live,g);
    }
    if(live.assignment.phase==ST_LEGACY_ACCEPTED && st_legacy_paid(&live) &&
       st_legacy_delivery(&live.assignment))return st_legacy_advance(&live,g);
    if(live.assignment.phase==ST_LEGACY_REPORT && st_legacy_advance(&live,g)){
        /* The player can spend the reward before the next checkpoint. */
        st_ach_observe(&live,g);
        return 1u;
    }
    return 0u;
}
uint8_t st_ach_live_training(void) ST_ACH_BANKED {
    STAchievementState saved;
    uint8_t slot=st_sram_selected_slot();
    uint8_t fresh;
    st_sram_read_achievements(&saved);
    fresh=!st_ach_has(saved.profile,ST_ACH_FLIGHT_SCHOOL);
    /* A valid career record is sufficient proof even if its optional token
     * is absent. Do not turn an already durable award into a repair failure. */
    if(fresh && !st_sram_training_complete(slot))return ST_ACH_TRAINING_FAILED;
    if(live_slot==slot){st_ach_training_complete(&live);durable[0]|=1u;}
    if(!fresh)return ST_ACH_TRAINING_ALREADY;
    st_audio_play(ST_AUDIO_ACHIEVEMENT);
    return ST_ACH_TRAINING_NEW;
}
void st_ach_live_view(STAchView *v,const STGame *g) ST_ACH_BANKED {
    STProfileProgress progress;
    STAchievementState saved;
    const STAchievementState *s=&saved;
    uint8_t i,slot=st_sram_selected_slot();
    memset(v,0,sizeof(*v));v->slot=slot;
    st_sram_load_progress(&progress);v->moon_wins=progress.moon_victories;
    if(g && live_slot==slot)s=&live;
    else{st_sram_read_achievements(&saved);g=0;v->profile_only=1u;}
    memcpy(v->earned,s->profile,ST_ACH_MASK_BYTES);memcpy(v->acknowledged,s->acknowledged,ST_ACH_MASK_BYTES);
    for(i=0u;i<ST_BUYABLE_SHIPS;i++)v->ships+=(s->purchased_models>>i)&1u;
    for(i=0u;i<ST_DIFFICULTIES;i++)v->classic_clears+=st_ach_has(s->profile,ST_ACH_MOON_BEGINNER+i);
    for(i=0u;i<3u;i++)v->core_clears+=s->scenario_best[i]!=0u;
    if(!g || !g->hull || g->game_over || g->encounter.active || g->encounter.arrival_pending)return;
    v->active=1u;v->difficulty=g->difficulty;v->mode=s->mode;
    /* Older incomplete review careers retain unknown starting proof. */
    v->budget=s->starting_budget;v->days=g->days;
    v->pirates=s->pirate_victories;v->margin=st_ach_margin_progress(s);
    v->destroyed=s->opponent_destroyed || g->kills;v->large_ship=(s->career_models & ~3u)!=0u;
    for(i=0u;i<ST_SYSTEMS;i++)v->visited+=(g->visited[i>>3]>>(i&7u))&1u;
}
uint8_t st_ach_live_notice_step(STAchNotice *n,STAchView *v,uint8_t safe) ST_ACH_BANKED {
    uint8_t i,slot=st_sram_selected_slot();
    STAchToast *t=&n->toast;
    if(!safe || live_slot!=slot || (t->count && t->slot!=slot)){
        uint8_t was_visible=t->count;
        n->quiet=0u;st_ach_ui_toast_tick(t,0u);
        return was_visible?ST_ACH_NOTICE_RESTORE:ST_ACH_NOTICE_NONE;
    }
    if(t->count){
        if(!st_ach_ui_toast_tick(t,1u))return ST_ACH_NOTICE_NONE;
        n->quiet=0u;
        return st_ach_ui_toast_ack(t,slot,live.profile,live.acknowledged)?ST_ACH_NOTICE_ACK:ST_ACH_NOTICE_RESTORE;
    }
    /* Only scan the eight durable flag bytes. No CRC, save or galaxy walk. */
    for(i=0u;i<ST_ACH_MASK_BYTES;i++)
        if(durable[i]&live.profile[i]&(uint8_t)~live.acknowledged[i])break;
    if(i==ST_ACH_MASK_BYTES){n->quiet=0u;return ST_ACH_NOTICE_NONE;}
    if(++n->quiet<ST_ACH_NOTICE_QUIET)return ST_ACH_NOTICE_NONE;
    n->quiet=0u;
    memset(v,0,sizeof(*v));v->slot=slot;
    for(i=0u;i<ST_ACH_MASK_BYTES;i++)v->earned[i]=durable[i]&live.profile[i];
    memcpy(v->acknowledged,live.acknowledged,ST_ACH_MASK_BYTES);
    return st_ach_ui_toast_start(t,v,1u)?ST_ACH_NOTICE_SHOW:ST_ACH_NOTICE_NONE;
}
#endif
