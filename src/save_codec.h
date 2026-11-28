/* Versioned, redundant cartridge save slots for a single SRAM bank.
 * GPL-2.0-or-later. ABI-specific payload format: bump VERSION when changing STGame.
 */
#ifndef STARPORT_SAVE_CODEC_H
#define STARPORT_SAVE_CODEC_H
#include "game.h"
#ifdef __SDCC
#define ST_SAVE_BANKED __banked
#else
#define ST_SAVE_BANKED
#endif
#define ST_SAVE_VERSION 5u
#define ST_SAVE_HEADER_BYTES 16u
#define ST_SAVE_SLOT_BYTES (ST_SAVE_HEADER_BYTES + sizeof(STGame))
#define ST_SAVE_RAM_BANK_BYTES 8192u
/* Compile-time SRAM capacity check (two independent recovery copies). */
typedef char st_save_two_slots_fit[(2u*ST_SAVE_SLOT_BYTES <= ST_SAVE_RAM_BANK_BYTES) ? 1 : -1];
uint8_t st_save_slot_valid(const volatile uint8_t *slot, uint32_t *sequence) ST_SAVE_BANKED;
uint8_t st_save_load_slots(STGame *g, const volatile uint8_t *ram) ST_SAVE_BANKED;
void st_save_store_slots(volatile uint8_t *ram, const STGame *g) ST_SAVE_BANKED;
#endif
