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
