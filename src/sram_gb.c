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
uint8_t st_sram_has_save(void){
    uint32_t seq;
    uint8_t valid;
    ENABLE_RAM;SWITCH_RAM(0);
    valid=st_save_slot_valid(ST_SRAM_BASE,&seq) ||
          st_save_slot_valid(ST_SRAM_BASE+ST_SAVE_SLOT_BYTES,&seq);
    DISABLE_RAM;
    return valid;
}
void st_sram_save(const STGame *g){
    ENABLE_RAM;SWITCH_RAM(0);
    st_save_store_slots(ST_SRAM_BASE,g);
    DISABLE_RAM;
}
