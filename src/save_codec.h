/* Versioned, redundant cartridge save slots for a single SRAM bank.
 * GPL-2.0-or-later. Single current ABI-specific game payload; no preview migrations.
 */
#ifndef STARPORT_SAVE_CODEC_H
#define STARPORT_SAVE_CODEC_H
#include "game.h"
#include "score_rules.h"
#include <stddef.h>
#ifdef __SDCC
#define ST_SAVE_BANKED __banked
#else
#define ST_SAVE_BANKED
#endif
/* Only the current ABI-specific layout is supported. No preview migrations.
 * Keep one format marker; change it on incompatible layout changes, including
 * same-size changes. The final v1 release is the first compatibility baseline. */
#define ST_SAVE_VERSION 10u
#define ST_SAVE_HEADER_BYTES 14u
#define ST_SAVE_GAME_BYTES sizeof(STGame)
#define ST_SAVE_SCORE_ENTRY_BYTES (ST_SCORE_MAX_NAME + 1u + 1u + 1u + 2u + 4u)
#define ST_SAVE_SCORE_BYTES (ST_SCORE_HIGHSCORES * ST_SAVE_SCORE_ENTRY_BYTES)
/* Stable little-endian profile: two-byte completed count, one ending mask,
 * one reserved unlock flag byte, 28 reserved bytes (all zero initially).
 * Unlike STGame, this block survives starting another career. */
#define ST_SAVE_PROGRESS_BYTES 32u
#define ST_PROFILE_DEFEAT (1u<<ST_SCORE_KILLED)
#define ST_PROFILE_RETIRED (1u<<ST_SCORE_RETIRED)
#define ST_PROFILE_MOON (1u<<ST_SCORE_MOON)
typedef struct {
    uint16_t completed;
    uint8_t endings,unlock_flags;
    uint8_t reserved[28];
} STProfileProgress;
#define ST_SAVE_PAYLOAD_BYTES (ST_SAVE_GAME_BYTES+ST_SAVE_SCORE_BYTES+ST_SAVE_PROGRESS_BYTES)
#define ST_SAVE_SLOT_BYTES (ST_SAVE_HEADER_BYTES+ST_SAVE_PAYLOAD_BYTES)
#define ST_SAVE_RAM_BANK_BYTES 8192u
#define ST_SAVE_FIELD_OFFSET(index,field) ((index)*ST_SAVE_SLOT_BYTES+ST_SAVE_HEADER_BYTES+offsetof(STGame,field))
#define ST_SAVE_SCORE_OFFSET(index) ((index)*ST_SAVE_SLOT_BYTES+ST_SAVE_HEADER_BYTES+ST_SAVE_GAME_BYTES)
#define ST_SAVE_PROGRESS_OFFSET(index) (ST_SAVE_SCORE_OFFSET(index)+ST_SAVE_SCORE_BYTES)
typedef char st_save_two_slots_fit[(2u*ST_SAVE_SLOT_BYTES <= ST_SAVE_RAM_BANK_BYTES) ? 1 : -1];
enum { ST_SAVE_EMPTY, ST_SAVE_ACTIVE, ST_SAVE_RESULT };
/* Validates the complete current slot, including its rankings. */
uint8_t st_save_slot_valid(const volatile uint8_t *slot, uint32_t *sequence) ST_SAVE_BANKED;
uint8_t st_save_has_slots(const volatile uint8_t *ram) ST_SAVE_BANKED;
uint8_t st_save_status_slots(const volatile uint8_t *ram) ST_SAVE_BANKED;
uint8_t st_save_load_slots(STGame *g, const volatile uint8_t *ram) ST_SAVE_BANKED;
uint8_t st_save_load_scores_slots(STHighScores *scores, const volatile uint8_t *ram) ST_SAVE_BANKED;
/* Independent of the top three scores: record every completed career once.
 * Return 0 and a zero profile if no compatible slot exists. */
uint8_t st_save_load_progress_slots(STProfileProgress *progress,const volatile uint8_t *ram) ST_SAVE_BANKED;
/* With no scores argument, retain the latest committed rankings.
 * Progress always carries forward and is committed atomically with the result. */
void st_save_store_profile_slots(volatile uint8_t *ram, const STGame *g,
                                 const STHighScores *scores) ST_SAVE_BANKED;
void st_save_store_slots(volatile uint8_t *ram, const STGame *g) ST_SAVE_BANKED;
#endif
