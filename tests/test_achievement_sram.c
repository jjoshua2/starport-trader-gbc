/* Selected-profile SRAM integration using the actual mapper adapter and codec.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include <gb/gb.h>
#include "sram_gb.h"
#include "career.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t ram[ST_SAVE_CAREERS][ST_SAVE_RAM_BANK_BYTES];
static uint8_t before[ST_SAVE_CAREERS][ST_SAVE_RAM_BANK_BYTES];
static uint8_t selected,enabled;
static STGame game,loaded;
static STAchievementState state,first,second;
static STHighScores scores;
void st_mock_enable_ram(void){assert(!enabled);enabled=1u;}
void st_mock_disable_ram(void){assert(enabled);enabled=0u;}
void st_mock_switch_ram(uint8_t bank){assert(enabled && bank<ST_SAVE_CAREERS);selected=bank;}
volatile uint8_t *st_mock_ram_window(void){assert(enabled);return ram[selected];}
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
int main(void){
    unsigned slot,good;STAchAction action;
    st_sram_restore_selected_slot();assert(st_sram_selected_slot()==0u && !enabled);
    st_scores_clear(&scores);
    assert(!st_sram_select_slot(ST_SAVE_CAREERS));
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
    puts("PASS: real selected-player SRAM adapter; four profiles, CRC-valid semantic fallback, torn commits, rejection and restore");
    return 0;
}
