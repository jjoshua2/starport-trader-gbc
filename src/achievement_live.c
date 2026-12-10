/* Live selected-profile state. Only accepted market actions are wired in
 * this review build; do not infer victory-style or encounter evidence.
 * GPL-2.0-or-later */
#ifdef ST_ACHIEVEMENT_REVIEW
#ifdef __SDCC
#pragma bank 69
#endif
#include <string.h>
#include <gb/gb.h>
#include "achievement_live.h"
#include "sram_gb.h"
#include "audio.h"
static STAchievementState live;
static uint8_t live_slot=ST_SAVE_CAREERS;
uint8_t st_ach_live_load(STGame *g) ST_ACH_BANKED {
    uint8_t result=st_sram_load_achievement_profile(g,&live);
    live_slot=result?st_sram_selected_slot():ST_SAVE_CAREERS;
    return result;
}
void st_ach_live_start(void) ST_ACH_BANKED {
    /* The existing replacement path has already attempted semantic recovery.
     * Preserve lifetime data, not any prior captain's career evidence. */
    st_sram_read_achievements(&live);
    st_ach_begin(&live);
    live_slot=st_sram_selected_slot();
}
uint8_t st_ach_live_save(const STGame *g,const STHighScores *scores) ST_ACH_BANKED {
    return st_sram_save_achievement_profile(live_slot,g,scores,&live);
}
uint8_t st_ach_live_trade(STGame *g,uint8_t good,uint16_t quantity,uint8_t sell) ST_ACH_BANKED {
    STAchAction evidence;
    uint8_t result;
    st_ach_action_capture(&evidence,g,sell?ST_ACH_ACT_SELL:ST_ACH_ACT_BUY,good);
    result=sell?st_game_sell(g,good,quantity):st_game_buy(g,good,quantity);
    if(live_slot==st_sram_selected_slot())
        st_ach_action_commit(&live,&evidence,g,result==ST_TRADE_OK,0u,0);
    return result;
}
uint8_t st_ach_live_training(void) ST_ACH_BANKED {
    STAchievementState saved;
    uint8_t slot=st_sram_selected_slot();
    uint8_t fresh;
    st_sram_read_achievements(&saved);
    fresh=!st_ach_has(saved.profile,ST_ACH_FLIGHT_SCHOOL);
    if(!st_sram_training_complete(slot))return 0u;
    if(live_slot==slot)st_ach_training_complete(&live);
    if(fresh)st_audio_play(ST_AUDIO_ACHIEVEMENT);
    return fresh;
}
void st_ach_live_view(STAchView *v,const STGame *g) ST_ACH_BANKED {
    STProfileProgress progress;
    STAchievementState saved;
    const STAchievementState *s=&saved;
    uint8_t i,slot=st_sram_selected_slot();
    memset(v,0,sizeof(*v));v->slot=slot;
    st_sram_load_progress(&progress);v->moon_wins=progress.moon_victories;
    if(g && live_slot==slot)s=&live;
    else{st_sram_read_achievements(&saved);g=0;}
    memcpy(v->earned,s->profile,ST_ACH_MASK_BYTES);memcpy(v->acknowledged,s->acknowledged,ST_ACH_MASK_BYTES);
    for(i=0u;i<ST_BUYABLE_SHIPS;i++)v->ships+=(s->purchased_models>>i)&1u;
    for(i=0u;i<ST_DIFFICULTIES;i++)v->classic_clears+=st_ach_has(s->profile,ST_ACH_MOON_BEGINNER+i);
    for(i=0u;i<3u;i++)v->core_clears+=s->scenario_best[i]!=0u;
    if(!g || !g->hull || g->game_over || g->encounter.active || g->encounter.arrival_pending)return;
    v->active=1u;v->difficulty=g->difficulty;v->mode=s->mode;
    /* No starting-budget proof until all real command paths are wired. */
    v->budget=s->starting_budget;v->days=g->days;
    v->pirates=s->pirate_victories;v->margin=st_ach_margin_progress(s);
    v->destroyed=s->opponent_destroyed || g->kills;v->large_ship=(s->career_models & ~3u)!=0u;
    for(i=0u;i<ST_SYSTEMS;i++)v->visited+=(g->visited[i>>3]>>(i&7u))&1u;
}
#endif
