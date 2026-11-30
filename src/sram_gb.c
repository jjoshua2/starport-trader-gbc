/* Battery-backed SRAM access for GBDK MBC5+RAM+battery cartridges.
 * The selected mapper is GBC cartridge type 0x1B (MBC5 RAM battery).
 */
#include <gb/gb.h>
#include "sram_gb.h"
#include "save_codec.h"
#define ST_SRAM_BASE ((volatile uint8_t *)0xA000u)
/* Two independent cartridge-wide metadata bytes outside both records
 * in bank zero. Each codeword includes its complemented data bits, so
 * every single-bit error is detected. No multi-byte publication window.
 * An invalid byte resets only its own setting, never a career record.
 * The previous pre-v1 C0..C3 selector is intentionally not accepted. */
#define ST_SRAM_SELECTOR_OFFSET (ST_SAVE_RAM_BANK_BYTES-1u)
#define ST_SRAM_SETTINGS_OFFSET (ST_SAVE_RAM_BANK_BYTES-2u)
#define ST_SRAM_SELECTOR(slot) (uint8_t)(0xA0u|(slot)|(((slot)^3u)<<2))
#define ST_SRAM_SETTINGS(flags) (uint8_t)(0x80u|(flags)|(((flags)^7u)<<3))
typedef char st_sram_metadata_fits[(2u*ST_SAVE_SLOT_BYTES<=ST_SRAM_SETTINGS_OFFSET)?1:-1];
typedef char st_sram_selector_capacity[(ST_SAVE_CAREERS==4u)?1:-1];
static uint8_t selected_slot;
void st_sram_restore_selected_slot(void){
    uint8_t marker;
    ENABLE_RAM; SWITCH_RAM(0u);
    marker=ST_SRAM_BASE[ST_SRAM_SELECTOR_OFFSET];
    selected_slot=(uint8_t)(marker&3u);
    if(marker!=ST_SRAM_SELECTOR(selected_slot))selected_slot=0u;
    SWITCH_RAM(selected_slot); DISABLE_RAM;
}
uint8_t st_sram_select_slot(uint8_t slot){
    if(slot>=ST_SAVE_CAREERS)return 0u;
    if(slot!=selected_slot){
        ENABLE_RAM; SWITCH_RAM(0u);
        ST_SRAM_BASE[ST_SRAM_SELECTOR_OFFSET]=ST_SRAM_SELECTOR(slot);
        selected_slot=slot;
        SWITCH_RAM(selected_slot); DISABLE_RAM;
    }
    return 1u;
}
uint8_t st_sram_selected_slot(void){return selected_slot;}
uint8_t st_sram_load_settings(void){
    uint8_t marker,flags;
    ENABLE_RAM; SWITCH_RAM(0u);
    marker=ST_SRAM_BASE[ST_SRAM_SETTINGS_OFFSET];
    SWITCH_RAM(selected_slot); DISABLE_RAM;
    flags=(uint8_t)(marker&7u);
    return marker==ST_SRAM_SETTINGS(flags)?flags:ST_SETTINGS_DEFAULT;
}
void st_sram_save_settings(uint8_t flags){
    uint8_t marker=ST_SRAM_SETTINGS(flags&7u);
    ENABLE_RAM; SWITCH_RAM(0u);
    if(ST_SRAM_BASE[ST_SRAM_SETTINGS_OFFSET]!=marker)
        ST_SRAM_BASE[ST_SRAM_SETTINGS_OFFSET]=marker;
    SWITCH_RAM(selected_slot); DISABLE_RAM;
}
uint8_t st_sram_slot_summary(uint8_t slot,char name[ST_SCORE_MAX_NAME+1u],uint16_t *days){
    uint8_t status;
    if(slot>=ST_SAVE_CAREERS){name[0]=0;*days=0;return ST_SAVE_EMPTY;}
    ENABLE_RAM; SWITCH_RAM(slot);
    status=st_save_summary_slots(ST_SRAM_BASE,name,days);
    SWITCH_RAM(selected_slot); DISABLE_RAM;
    return status;
}
/* Union of each career's top three is sufficient for the overall top three.
 * Never write the aggregate back into a career: doing so duplicates entries
 * and destroys profile isolation. All results commit with their own career. */
void st_sram_load_all_scores(STHighScores *scores){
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
    SWITCH_RAM(selected_slot); DISABLE_RAM;
}
uint8_t st_sram_load_legacy_entry(STLegacyEntry *entry,uint8_t position){
    uint8_t success;
    ENABLE_RAM; SWITCH_RAM(selected_slot);
    success=st_save_load_legacy_entry(entry,ST_SRAM_BASE,position);
    DISABLE_RAM;
    return success;
}
uint8_t st_sram_load(STGame *g){
    uint8_t success;
    ENABLE_RAM; SWITCH_RAM(selected_slot);
    success=st_save_recover_slots(g,ST_SRAM_BASE);
    DISABLE_RAM;
    return success;
}
uint8_t st_sram_save_status(void){
    uint8_t valid;
    ENABLE_RAM;SWITCH_RAM(selected_slot);
    valid=st_save_status_slots(ST_SRAM_BASE);
    DISABLE_RAM;
    return valid;
}
uint8_t st_sram_load_scores(STHighScores *scores){
    uint8_t success;
    ENABLE_RAM; SWITCH_RAM(selected_slot);
    success=st_save_load_scores_slots(scores,ST_SRAM_BASE);
    DISABLE_RAM;
    return success;
}
uint8_t st_sram_load_progress(STProfileProgress *progress){
    uint8_t success;
    ENABLE_RAM; SWITCH_RAM(selected_slot);
    success=st_save_load_progress_slots(progress,ST_SRAM_BASE);
    DISABLE_RAM;
    return success;
}
void st_sram_save_profile(const STGame *g,const STHighScores *scores){
    ENABLE_RAM;SWITCH_RAM(selected_slot);
    st_save_store_profile_slots(ST_SRAM_BASE,g,scores);
    DISABLE_RAM;
}
void st_sram_save(const STGame *g){
    st_sram_save_profile(g,0);
}
