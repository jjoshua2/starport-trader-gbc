/* Battery-backed SRAM access for GBDK MBC5+RAM+battery cartridges.
 * The selected mapper is GBC cartridge type 0x1B (MBC5 RAM battery).
 */
#include <gb/gb.h>
#include "sram_gb.h"
#include "save_codec.h"
#define ST_SRAM_BASE ((volatile uint8_t *)0xA000u)
uint8_t st_sram_load(STGame *g){
    uint8_t success;
    ENABLE_RAM; SWITCH_RAM(0);
    success=st_save_load_slots(g,ST_SRAM_BASE);
    DISABLE_RAM;
    return success;
}
uint8_t st_sram_save_status(void){
    uint8_t valid;
    ENABLE_RAM;SWITCH_RAM(0);
    valid=st_save_status_slots(ST_SRAM_BASE);
    DISABLE_RAM;
    return valid;
}
uint8_t st_sram_load_scores(STHighScores *scores){
    uint8_t success;
    ENABLE_RAM; SWITCH_RAM(0);
    success=st_save_load_scores_slots(scores,ST_SRAM_BASE);
    DISABLE_RAM;
    return success;
}
void st_sram_save_profile(const STGame *g,const STHighScores *scores){
    ENABLE_RAM;SWITCH_RAM(0);
    st_save_store_profile_slots(ST_SRAM_BASE,g,scores);
    DISABLE_RAM;
}
void st_sram_save(const STGame *g){
    st_sram_save_profile(g,0);
}
uint8_t st_sram_load_preferences(void){
    uint8_t flags;
    ENABLE_RAM; SWITCH_RAM(0);
    flags=st_save_load_preferences(ST_SRAM_BASE);
    DISABLE_RAM;
    return flags;
}
void st_sram_save_preferences(uint8_t flags){
    ENABLE_RAM; SWITCH_RAM(0);
    st_save_store_preferences(ST_SRAM_BASE,flags);
    DISABLE_RAM;
}
