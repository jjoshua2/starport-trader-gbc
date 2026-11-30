/* Low-frequency cartridge UI settings, separate from fixed-bank career I/O.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 2
#include <gb/gb.h>
#include "sram_gb.h"
#include "main_game.h"
#include "career.h"
#include "encounter_ui.h"
#define ST_SRAM_BASE ((volatile uint8_t *)0xA000u)
#define ST_SRAM_SETTINGS(flags) (uint8_t)(0x80u|(flags)|(((flags)^7u)<<3))

uint8_t st_sram_load_settings(void) __banked {
    uint8_t marker,flags;
    ENABLE_RAM; SWITCH_RAM(0u);
    marker=ST_SRAM_BASE[ST_SRAM_SETTINGS_OFFSET];
    SWITCH_RAM(st_sram_selected_slot()); DISABLE_RAM;
    flags=(uint8_t)(marker&7u);
    return marker==ST_SRAM_SETTINGS(flags)?flags:ST_SETTINGS_DEFAULT;
}
void st_sram_save_settings(uint8_t flags) __banked {
    uint8_t marker=ST_SRAM_SETTINGS(flags&7u);
    ENABLE_RAM; SWITCH_RAM(0u);
    if(ST_SRAM_BASE[ST_SRAM_SETTINGS_OFFSET]!=marker)
        ST_SRAM_BASE[ST_SRAM_SETTINGS_OFFSET]=marker;
    SWITCH_RAM(st_sram_selected_slot()); DISABLE_RAM;
}

/* Prepare one complete hidden turn in-place. The current CRC save is the
 * rollback image, avoiding a second 3.9 KiB STGame in working RAM. */
uint8_t st_auto_prepare_round(STGame *g,STHighScores *scores,uint8_t action,
                              uint8_t *feedback) __banked {
    uint8_t index=ST_SAVE_NO_SLOT;
    st_auto_capture_begin();
    *feedback=st_game_encounter_action(g,action);
    if(*feedback!=ST_ENC_OUTCOME_INVALID){
        if(!g->game_over || st_career_finish(g,scores,ST_CAREER_DEFEAT)){
            ENABLE_RAM; SWITCH_RAM(st_sram_selected_slot());
            index=st_save_prepare_profile_slots(ST_SRAM_BASE,g,g->game_over?scores:0);
            DISABLE_RAM;
            if(index!=ST_SAVE_NO_SLOT && *feedback==ST_ENC_OUTCOME_STILL_FIGHTING)
                st_prepare_auto_hud(g);
        }
    }
    /* A latched tap has priority even when released before CRC completes. */
    if(st_auto_capture_end())return ST_SAVE_NO_SLOT;
    return index;
}
uint8_t st_sram_publish_prepared(uint8_t index) __banked {
    uint8_t ok;
    ENABLE_RAM; SWITCH_RAM(st_sram_selected_slot());
    ok=st_save_publish_slots(ST_SRAM_BASE,index);
    DISABLE_RAM;
    return ok;
}
uint8_t st_sram_cancel_prepared(STGame *g,STHighScores *scores) __banked {
    uint8_t ok;
    ENABLE_RAM; SWITCH_RAM(st_sram_selected_slot());
    ok=st_save_cancel_prepared_slots(g,ST_SRAM_BASE);
    if(ok)ok=st_save_load_scores_slots(scores,ST_SRAM_BASE);
    DISABLE_RAM;
    return ok;
}
