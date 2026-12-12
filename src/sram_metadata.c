/* Low-frequency cartridge UI settings, separate from fixed-bank career I/O.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 2
#include <gb/gb.h>
#include "sram_gb.h"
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

/* Menu-only queries and future legacy readers belong in switchable ROM.
 * The career load/save wrappers are now in bank 4; only the selected-slot
 * accessor remains fixed so these routines can use it without a switch. */
uint8_t st_sram_result_best(void) __banked {
    uint8_t result;
    ENABLE_RAM; SWITCH_RAM(st_sram_selected_slot());
    result=st_save_result_best(ST_SRAM_BASE);
    DISABLE_RAM;
    return result;
}
uint8_t st_sram_slot_summary(uint8_t slot,char name[ST_SCORE_MAX_NAME+1u],uint16_t *days) __banked {
    uint8_t status;
    if(slot>=ST_SAVE_CAREERS){name[0]=0;*days=0;return ST_SAVE_EMPTY;}
    ENABLE_RAM; SWITCH_RAM(slot);
    status=st_save_summary_slots(ST_SRAM_BASE,name,days);
    SWITCH_RAM(st_sram_selected_slot()); DISABLE_RAM;
    return status;
}
/* Union of each career's top three is sufficient for the overall top three.
 * Never write the aggregate back into a career: doing so duplicates entries
 * and destroys profile isolation. All results commit with their own career. */
void st_sram_load_all_scores(STHighScores *scores) __banked {
    STHighScores local;
    uint8_t slot,i;
    st_scores_clear(scores);
    ENABLE_RAM;
    for(slot=0;slot<ST_SAVE_CAREERS;slot++){
        SWITCH_RAM(slot);
        if(st_save_load_scores_slots(&local,ST_SRAM_BASE)){
            for(i=0;i<ST_SCORE_HIGHSCORES;i++)
                (void)st_scores_insert(scores,&local.entries[i]);
        }
    }
    SWITCH_RAM(st_sram_selected_slot()); DISABLE_RAM;
}
uint8_t st_sram_load_legacy_entry(STLegacyEntry *entry,uint8_t position) __banked {
    uint8_t success;
    ENABLE_RAM; SWITCH_RAM(st_sram_selected_slot());
    success=st_save_load_legacy_entry(entry,ST_SRAM_BASE,position);
    DISABLE_RAM;
    return success;
}
uint8_t st_sram_load_status_scores(STHighScores *scores) __banked {
    uint8_t status;
    ENABLE_RAM; SWITCH_RAM(st_sram_selected_slot());
#ifdef ST_TITLE_META_REFERENCE
    status=st_save_status_slots(ST_SRAM_BASE);
    (void)st_save_load_scores_slots(scores,ST_SRAM_BASE);
#else
    status=st_save_load_status_scores_slots(scores,ST_SRAM_BASE);
#endif
    DISABLE_RAM;
    return status;
}
uint8_t st_sram_load_scores(STHighScores *scores) __banked {
    uint8_t success;
    ENABLE_RAM; SWITCH_RAM(st_sram_selected_slot());
    success=st_save_load_scores_slots(scores,ST_SRAM_BASE);
    DISABLE_RAM;
    return success;
}
uint8_t st_sram_load_progress(STProfileProgress *progress) __banked {
    uint8_t success;
    ENABLE_RAM; SWITCH_RAM(st_sram_selected_slot());
    success=st_save_load_progress_slots(progress,ST_SRAM_BASE);
    DISABLE_RAM;
    return success;
}
