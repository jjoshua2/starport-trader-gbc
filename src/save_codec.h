/* Versioned, redundant cartridge save slots for a single SRAM bank.
 * GPL-2.0-or-later. ABI-specific game payload: bump VERSION when changing STGame.
 */
#ifndef STARPORT_SAVE_CODEC_H
#define STARPORT_SAVE_CODEC_H
#include "game.h"
#include "score_rules.h"
#ifdef __SDCC
#define ST_SAVE_BANKED __banked
#else
#define ST_SAVE_BANKED
#endif
#define ST_SAVE_VERSION 6u
#define ST_SAVE_HEADER_BYTES 16u
#define ST_SAVE_SLOT_BYTES (ST_SAVE_HEADER_BYTES + sizeof(STGame))
#define ST_SAVE_RAM_BANK_BYTES 8192u
/* Preserve the two v5 game slots at their original offsets. Each v6 slot also
 * owns a trailer containing three explicitly encoded ranking entries. */
#define ST_SAVE_SCORE_ENTRY_BYTES (ST_SCORE_MAX_NAME + 1u + 1u + 1u + 2u + 4u)
#define ST_SAVE_SCORE_BYTES (ST_SCORE_HIGHSCORES * ST_SAVE_SCORE_ENTRY_BYTES)
typedef char st_save_two_slots_fit[(2u*(ST_SAVE_SLOT_BYTES+ST_SAVE_SCORE_BYTES) <= ST_SAVE_RAM_BANK_BYTES) ? 1 : -1];
/* Validates the game section of either supported format. */
uint8_t st_save_slot_valid(const volatile uint8_t *slot, uint32_t *sequence) ST_SAVE_BANKED;
uint8_t st_save_has_slots(const volatile uint8_t *ram) ST_SAVE_BANKED;
uint8_t st_save_load_slots(STGame *g, const volatile uint8_t *ram) ST_SAVE_BANKED;
uint8_t st_save_load_scores_slots(STHighScores *scores, const volatile uint8_t *ram) ST_SAVE_BANKED;
/* With no scores argument, retain the latest committed rankings. */
void st_save_store_profile_slots(volatile uint8_t *ram, const STGame *g,
                                 const STHighScores *scores) ST_SAVE_BANKED;
void st_save_store_slots(volatile uint8_t *ram, const STGame *g) ST_SAVE_BANKED;
#endif
