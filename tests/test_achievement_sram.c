/* Selected-profile SRAM integration using the actual mapper adapter and codec.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include <gb/gb.h>
#include "sram_gb.h"
#include "career.h"
#include "achievement_live.h"
#include "audio.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t ram[ST_SAVE_CAREERS][ST_SAVE_RAM_BANK_BYTES];
static uint8_t before[ST_SAVE_CAREERS][ST_SAVE_RAM_BANK_BYTES];
static uint8_t selected,enabled;
static unsigned chimes;
static STGame game,loaded;
static STAchievementState state,first,second;
static STHighScores scores;
void st_mock_enable_ram(void){assert(!enabled);enabled=1u;}
void st_mock_disable_ram(void){assert(enabled);enabled=0u;}
void st_mock_switch_ram(uint8_t bank){assert(enabled && bank<ST_SAVE_CAREERS);selected=bank;}
volatile uint8_t *st_mock_ram_window(void){assert(enabled);return ram[selected];}
/* Native test substitutes only mapper and audio hardware; runtime and
 * game/codec functions are the actual review implementation. */
void st_audio_play(uint8_t cue){assert(cue==ST_AUDIO_ACHIEVEMENT);++chimes;}
uint8_t st_sram_load_progress(STProfileProgress *progress){
    uint8_t result;
    ENABLE_RAM;SWITCH_RAM(st_sram_selected_slot());
    result=st_save_load_progress_slots(progress,ST_SRAM_BASE);
    DISABLE_RAM;return result;
}
static void select_player(uint8_t player){
    assert(st_sram_select_slot(player));assert(!enabled);
    st_sram_restore_selected_slot();assert(!enabled && st_sram_selected_slot()==player);
}
static void seal(uint8_t *slot){
    /* Independent reference CRC, to exercise semantic rather than CRC fallback. */
    uint16_t crc=0xffffu;unsigned i,j;
    for(i=4u;i<ST_SAVE_SLOT_BYTES;i++){
        if(i==12u || i==13u)continue;
        crc^=(uint16_t)slot[i]<<8;
        for(j=0u;j<8u;j++)crc=(uint16_t)((crc<<1)^((crc&0x8000u)?0x1021u:0u));
    }
    slot[12]=(uint8_t)crc;slot[13]=(uint8_t)(crc>>8);
}
static void notice_wait(STAchNotice *n,STAchView *v){
    unsigned i;
    for(i=0u;i<ST_ACH_NOTICE_QUIET-1u;i++)assert(st_ach_live_notice_step(n,v,1u)==ST_ACH_NOTICE_NONE);
    assert(st_ach_live_notice_step(n,v,1u)==ST_ACH_NOTICE_SHOW);
}
static void notice_finish(STAchNotice *n,STAchView *v){
    unsigned i;
    for(i=0u;i<ST_ACH_UI_TOAST_FRAMES-1u;i++)assert(st_ach_live_notice_step(n,v,1u)==ST_ACH_NOTICE_NONE);
    assert(st_ach_live_notice_step(n,v,1u)==ST_ACH_NOTICE_ACK);
}
int main(void){
    unsigned slot,good;STAchAction action;
    st_sram_restore_selected_slot();assert(st_sram_selected_slot()==0u && !enabled);
    st_scores_clear(&scores);
    assert(!st_sram_select_slot(ST_SAVE_CAREERS));
    /* A genuinely empty selected profile earns training without a fake
     * STGame, rankings, or a CRC career record. Save adoption is automatic. */
    select_player(2u);
    assert(!st_sram_training_complete(1u) && !enabled);
    assert(st_sram_training_complete(2u) && !enabled);
    assert(!st_save_has_slots(ram[2]));
    memset(&state,0xff,sizeof(state));
    assert(st_sram_read_achievements(&state) && st_ach_has(state.profile,ST_ACH_FLIGHT_SCHOOL));
    assert(!st_ach_has(state.career,ST_ACH_FLIGHT_SCHOOL) && st_ach_state_valid(&state));
    memcpy(before,ram,sizeof(ram));
    assert(st_sram_training_complete(2u) && !memcmp(before,ram,sizeof(ram)));
    select_player(1u);assert(!st_sram_read_achievements(&state));
    select_player(2u);assert(st_sram_read_achievements(&state));
    assert(st_game_new(&game,94999u,0u));memset(&state,0,sizeof(state));
    assert(st_ach_capture_start(&state,&game,20u));
    assert(st_sram_save_achievement_profile(2u,&game,&scores,&state));
    assert(st_ach_has(state.profile,ST_ACH_FLIGHT_SCHOOL));
    assert(st_save_load_achievements(&first,ram[2]) && st_ach_equal(&first,&state));
    /* The journal is independent of career rollback, but a single bit
     * corruption in an empty journal cannot fabricate an award. */
    memset(ram[2],0,sizeof(ram[2]));ram[2][ST_SRAM_TRAINING_OFFSET]=0xa4u;
    assert(!st_sram_read_achievements(&state));
    memset(ram[2],0,sizeof(ram[2]));
    select_player(0u);
    for(slot=0u;slot<ST_SAVE_CAREERS;slot++){
        select_player((uint8_t)slot);memset(&state,0xff,sizeof(state));
        assert(!st_sram_read_achievements(&state) && !enabled && st_ach_state_valid(&state));
        memset(&state,0xff,sizeof(state));
        assert(st_sram_load_achievement_profile(&loaded,&state)==ST_RESTORE_FAILED && !enabled && st_ach_state_valid(&state));
        assert(st_game_new(&game,95000u+slot,0u));assert(st_ach_capture_start(&state,&game,20u));
        assert(st_career_copy_name(game.commander_name,"SRAM TEST"));
        memcpy(before,ram,sizeof(ram));
        assert(st_sram_save_achievement_profile((uint8_t)slot,&game,&scores,&state) && !enabled);first=state;
        for(good=0u;good<ST_SAVE_CAREERS;good++)if(good!=slot)assert(!memcmp(before[good],ram[good],sizeof(ram[good])));
        if(slot&1u)st_ach_training_complete(&state);
        else{
            for(good=0u;good<ST_GOODS;good++){
                st_ach_action_capture(&action,&game,ST_ACH_ACT_BUY,(uint8_t)good);
                if(st_game_buy(&game,(uint8_t)good,1u)==ST_TRADE_OK)break;
            }
            assert(good<ST_GOODS);st_ach_action_commit(&state,&action,&game,1u,0u,0);
        }
        assert(st_sram_save_achievement_profile((uint8_t)slot,&game,&scores,&state));second=state;
        assert(st_sram_load_achievement_profile(&loaded,&state)==ST_RESTORE_OK && !enabled);
        assert(!memcmp(&game,&loaded,sizeof(game)) && st_ach_equal(&state,&second));
        memcpy(before,ram,sizeof(ram));
        assert(!st_sram_save_achievement_profile((uint8_t)((slot+1u)%ST_SAVE_CAREERS),&game,&scores,&state) && !enabled);
        assert(!memcmp(before,ram,sizeof(ram)));
        state.starting_budget=26u;
        assert(!st_sram_save_achievement_profile((uint8_t)slot,&game,&scores,&state) && !enabled);
        assert(!memcmp(before,ram,sizeof(ram)));state=second;
        /* Torn publication: both the game and achievements come from copy A. */
        ram[slot][ST_SAVE_SLOT_BYTES+3u]=0u;
        assert(st_sram_load_achievement_profile(&loaded,&state)==ST_RESTORE_OK && st_ach_equal(&state,&first));
        memcpy(ram[slot],before[slot],sizeof(ram[slot]));
        /* CRC-valid, impossible starting budget. Reject B and retire its marker,
         * with no new CRC check/selection to read the achievement state. */
        ram[slot][ST_SAVE_ACH_OFFSET(1u)+ST_ACH_STATE_BYTES-2u]=26u;seal(ram[slot]+ST_SAVE_SLOT_BYTES);
        assert(st_save_slot_valid(ram[slot]+ST_SAVE_SLOT_BYTES,0));
        assert(st_sram_load_achievement_profile(&loaded,&state)==ST_RESTORE_RECOVERED && !enabled);
        assert(st_ach_equal(&state,&first) && !st_save_slot_valid(ram[slot]+ST_SAVE_SLOT_BYTES,0));
        assert(st_sram_read_achievements(&state) && st_ach_equal(&state,&first));
        /* Re-publish after recovery using the real adapter. */
        state=second;assert(st_sram_save_achievement_profile((uint8_t)slot,&game,&scores,&state));
        assert(st_sram_load_achievement_profile(&loaded,&state)==ST_RESTORE_OK && !memcmp(&loaded,&game,sizeof(game)));
    }
    for(slot=0u;slot<ST_SAVE_CAREERS;slot++){
        select_player((uint8_t)slot);assert(st_sram_read_achievements(&state) && !enabled);
        assert(st_ach_has(state.profile,ST_ACH_FLIGHT_SCHOOL)==(slot&1u));
        assert(st_ach_has(state.profile,ST_ACH_OPEN_BUSINESS)==!(slot&1u));
    }
    /* Test the actual game-facing review runtime, not the isolated observer. */
    memset(ram,0,sizeof(ram));select_player(0u);
    {STAchView view,notice_view;STAchNotice notice={0};unsigned tick;
     st_ach_live_view(&view,0);assert(!view.active && !view.earned[0]);
     assert(st_ach_live_training() && chimes==1u);
     assert(!st_ach_live_training() && chimes==1u);
     st_ach_live_view(&view,0);assert(view.earned[0]==1u && !view.active);
     assert(!st_save_has_slots(ram[0]));
     assert(st_game_new(&game,95600u,0u));st_ach_live_start();
     assert(st_ach_live_save(&game,&scores));
     /* Pending journal completion is offered only from a durable profile. */
     notice_wait(&notice,&notice_view);assert(notice.toast.count==1u && notice.toast.ids[0]==ST_ACH_FLIGHT_SCHOOL);
     notice_finish(&notice,&notice_view);assert(st_ach_live_save(&game,&scores));
     assert(st_ach_live_trade(&game,ST_GOODS,1u,0u)!=ST_TRADE_OK);
     st_ach_live_view(&view,&game);assert(view.earned[0]==1u && view.active);
     for(good=0u;good<ST_GOODS;good++)if(st_ach_live_trade(&game,(uint8_t)good,1u,0u)==ST_TRADE_OK)break;
     assert(good<ST_GOODS);
     st_ach_live_view(&view,&game);assert(view.earned[0]==5u);
     st_ach_live_view(&view,0);assert(view.earned[0]==1u); /* title shows only durable facts */
     /* Unsaved market awards must not start a notice, even after quiet time. */
     for(tick=0u;tick<2u*ST_ACH_NOTICE_QUIET;tick++)assert(st_ach_live_notice_step(&notice,&notice_view,1u)==ST_ACH_NOTICE_NONE);
     assert(st_ach_live_save(&game,&scores));
     notice_wait(&notice,&notice_view);assert(notice.toast.count==1u && notice.toast.ids[0]==ST_ACH_OPEN_BUSINESS);
     for(tick=0u;tick<ST_ACH_UI_TOAST_FRAMES-1u;tick++)assert(st_ach_live_notice_step(&notice,&notice_view,1u)==ST_ACH_NOTICE_NONE);
     assert(st_ach_live_notice_step(&notice,&notice_view,0u)==ST_ACH_NOTICE_RESTORE);
     st_ach_live_view(&view,&game);assert(view.acknowledged[0]==1u);
     notice_wait(&notice,&notice_view);
     select_player(1u);
     assert(st_ach_live_notice_step(&notice,&notice_view,1u)==ST_ACH_NOTICE_RESTORE);
     select_player(0u);notice_wait(&notice,&notice_view);notice_finish(&notice,&notice_view);
     st_ach_live_view(&view,&game);assert(view.acknowledged[0]==5u);
     /* Completion is in RAM until the normal dirty-save checkpoint. */
     st_ach_live_view(&view,0);assert(view.acknowledged[0]==1u);
     assert(st_ach_live_save(&game,&scores));
     assert(st_ach_live_load(&loaded)==ST_RESTORE_OK && !memcmp(&game,&loaded,sizeof(game)));
     st_ach_live_view(&view,&loaded);assert(view.earned[0]==5u && view.acknowledged[0]==5u);
     for(tick=0u;tick<2u*ST_ACH_NOTICE_QUIET;tick++)assert(st_ach_live_notice_step(&notice,&notice_view,1u)==ST_ACH_NOTICE_NONE);
     select_player(1u);st_ach_live_view(&view,0);assert(!view.earned[0]);
     assert(!st_ach_live_save(&game,&scores));
     select_player(0u);assert(st_ach_live_load(&loaded)==ST_RESTORE_OK);
     assert(st_game_new(&game,95601u,0u));st_ach_live_start();
     assert(st_ach_live_save(&game,&scores));
     st_ach_live_view(&view,&game);assert(view.earned[0]==5u && view.active);
     assert(st_sram_read_achievements(&state) && !st_ach_has(state.career,ST_ACH_OPEN_BUSINESS));
    }
    puts("PASS: real selected-player SRAM adapter; four profiles, CRC-valid semantic fallback, torn commits, rejection and restore");
    puts("PASS: actual review runtime training, real trade, durable title view, live view and career replacement");
    puts("PASS: live notice waits for committed awards, cancel/profile guard, timed acknowledgment, durable reload");
    return 0;
}
