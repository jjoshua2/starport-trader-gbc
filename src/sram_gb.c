/* Battery-backed SRAM access for GBDK MBC5+RAM+battery cartridges.
 * The selected mapper is GBC cartridge type 0x1B (MBC5 RAM battery).
 */
#ifdef __SDCC
#pragma bank 4
#endif
#include <gb/gb.h>
#include "sram_gb.h"
#include "save_codec.h"
#ifdef ST_ACHIEVEMENT_SAVE_LAB
#include "achievement_legacy.h"
#endif
#ifndef ST_SRAM_BASE
#define ST_SRAM_BASE ((volatile uint8_t *)0xA000u)
#endif
/* Two independent cartridge-wide metadata bytes outside both records
 * in bank zero. Each codeword includes its complemented data bits, so
 * every single-bit error is detected. No multi-byte publication window.
 * An invalid byte resets only its own setting, never a career record.
 * The previous pre-v1 C0..C3 selector is intentionally not accepted. */
#define ST_SRAM_SELECTOR_OFFSET (ST_SAVE_RAM_BANK_BYTES-1u)
#define ST_SRAM_SELECTOR(slot) (uint8_t)(0xA0u|(slot)|(((slot)^3u)<<2))
typedef char st_sram_metadata_fits[(2u*ST_SAVE_SLOT_BYTES<=ST_SRAM_SETTINGS_OFFSET)?1:-1];
typedef char st_sram_selector_capacity[(ST_SAVE_CAREERS==4u)?1:-1];
static uint8_t selected_slot;
void st_sram_restore_selected_slot(void) __banked {
    uint8_t marker;
    ENABLE_RAM; SWITCH_RAM(0u);
    marker=ST_SRAM_BASE[ST_SRAM_SELECTOR_OFFSET];
    selected_slot=(uint8_t)(marker&3u);
    if(marker!=ST_SRAM_SELECTOR(selected_slot))selected_slot=0u;
    SWITCH_RAM(selected_slot); DISABLE_RAM;
}
uint8_t st_sram_select_slot(uint8_t slot) __banked {
    if(slot>=ST_SAVE_CAREERS)return 0u;
    if(slot!=selected_slot){
        ENABLE_RAM; SWITCH_RAM(0u);
        ST_SRAM_BASE[ST_SRAM_SELECTOR_OFFSET]=ST_SRAM_SELECTOR(slot);
        selected_slot=slot;
        SWITCH_RAM(selected_slot); DISABLE_RAM;
    }
    return 1u;
}
/* Hot accessor is callable from any selected ROM bank. */
uint8_t st_sram_selected_slot(void) __nonbanked {return selected_slot;}
#ifdef ST_ACHIEVEMENT_SAVE_LAB
/* The codeword has four set bits and is distinct from erased RAM. A
 * single-bit error cannot turn an empty or valid token into another award.
 * Separate from the career CRC because training can occur with no career.
 * Every later career write also incorporates the award in the CRC record.
 * Explicit profile reset must clear this byte along with the two records. */
#define ST_TRAINING_COMPLETE 0xa5u
typedef char st_training_fits[(2u*ST_SAVE_SLOT_BYTES<=ST_SRAM_TRAINING_OFFSET)?1:-1];
static uint8_t training_earned(void){return ST_SRAM_BASE[ST_SRAM_TRAINING_OFFSET]==ST_TRAINING_COMPLETE;}
uint8_t st_sram_has_training(void) __banked {
    uint8_t result;
    ENABLE_RAM; SWITCH_RAM(selected_slot);
    result=training_earned();
    DISABLE_RAM;
    return result;
}
uint8_t st_sram_training_complete(uint8_t expected_slot) __banked {
    uint8_t result;
    if(expected_slot!=selected_slot)return 0u;
    ENABLE_RAM; SWITCH_RAM(selected_slot);
    if(!training_earned()){
#ifdef __SDCC
        /* Instruction boundary for rejecting the actual SRAM write in PyBoy. */
        __asm
            .globl _st_training_token_write
            _st_training_token_write = .
        __endasm;
#endif
        ST_SRAM_BASE[ST_SRAM_TRAINING_OFFSET]=ST_TRAINING_COMPLETE;
    }
    /* Confirm the selected cartridge bank accepted the token before disabling
     * its RAM window or publishing the award to the live profile. */
    result=training_earned();
    DISABLE_RAM;
    return result;
}
#ifdef ST_ACHIEVEMENT_REVIEW
uint8_t st_sram_frontier_menu(STFrontierRecord *out) __banked {
    uint8_t result;
    ENABLE_RAM;SWITCH_RAM(selected_slot);
    result=st_save_frontier_menu(out,ST_SRAM_BASE);
    DISABLE_RAM;
    return result;
}
#endif
uint8_t st_sram_load_achievement_profile(STGame *g,STAchievementState *achievement) __banked {
    uint8_t result;
    ENABLE_RAM; SWITCH_RAM(selected_slot);
    result=st_save_recover_achievements(g,achievement,ST_SRAM_BASE);
    if(result && training_earned())st_ach_training_complete(achievement);
    DISABLE_RAM;
    return result;
}
uint8_t st_sram_save_achievement_profile(uint8_t expected_slot,const STGame *g,const STHighScores *scores,STAchievementState *achievement) __banked {
    uint8_t result;
    /* Refuse a delayed save from a previously selected player. */
    if(expected_slot!=selected_slot || !g || !achievement)return 0u;
    ENABLE_RAM; SWITCH_RAM(selected_slot);
    if(training_earned() && !st_ach_has(achievement->profile,ST_ACH_FLIGHT_SCHOOL)){
        STAchievementState staged=*achievement;
        /* Preserve failed-save semantics: do not modify the caller on error. */
        if(!st_ach_state_valid(&staged))result=0u;
        else{
            st_ach_training_complete(&staged);
            result=st_save_store_achievement_slots(ST_SRAM_BASE,g,scores,&staged);
            if(result)*achievement=staged;
        }
    }else result=st_save_store_achievement_slots(ST_SRAM_BASE,g,scores,achievement);
    DISABLE_RAM;
    return result;
}
uint8_t st_sram_read_achievements(STAchievementState *achievement) __banked {
    uint8_t result;
    if(!achievement)return 0u;
    ENABLE_RAM; SWITCH_RAM(selected_slot);
    result=st_save_load_achievements(achievement,ST_SRAM_BASE);
    if(training_earned()){st_ach_training_complete(achievement);result=1u;}
    DISABLE_RAM;
    return result;
}
uint8_t st_sram_load_ng_scores(STNGScores *scores) __banked {
    uint8_t result;
    ENABLE_RAM;SWITCH_RAM(selected_slot);
    result=st_save_load_ng_scores(scores,ST_SRAM_BASE);
    DISABLE_RAM;return result;
}
uint8_t st_sram_offer_legacy(uint8_t expected_slot,STAchievementState *achievement,const STGame *g) __banked {
    uint8_t result;
    if(expected_slot!=selected_slot || !achievement || !g)return 0u;
    ENABLE_RAM;SWITCH_RAM(selected_slot);
    result=st_legacy_offer(achievement,g,ST_SRAM_BASE);
    DISABLE_RAM;return result;
}
#else
uint8_t st_sram_load(STGame *g) __banked {
    uint8_t success;
    ENABLE_RAM; SWITCH_RAM(selected_slot);
    success=st_save_recover_slots(g,ST_SRAM_BASE);
    DISABLE_RAM;
    return success;
}
static uint8_t save_profile(const STGame *g,const STHighScores *scores){
    uint8_t ok;
    ENABLE_RAM;SWITCH_RAM(selected_slot);
    ok=st_save_store_profile_slots(ST_SRAM_BASE,g,scores);
    DISABLE_RAM;
    return ok;
}
uint8_t st_sram_save_profile(const STGame *g,const STHighScores *scores) __banked {
    return save_profile(g,scores);
}
uint8_t st_sram_save(const STGame *g) __banked {
    return save_profile(g,0);
}
#endif
