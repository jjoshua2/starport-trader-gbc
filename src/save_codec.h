/* Versioned, redundant cartridge save slots for a single SRAM bank.
 * GPL-2.0-or-later. ABI-specific game payload: bump VERSION when changing STGame.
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
#define ST_SAVE_VERSION 9u
#define ST_SAVE_CAMPAIGN_VERSION 8u
#define ST_SAVE_SERVICES_VERSION 7u
#define ST_SAVE_RANKINGS_VERSION 6u
#define ST_SAVE_LEGACY_VERSION 5u
#define ST_SAVE_HEADER_BYTES 16u
/* v5/v6 used the ABI layout of the core. Write new fields separately so
 * both old slots and v6 rankings can be read at their original addresses. */
#define ST_SAVE_CORE_BYTES offsetof(STGame,services)
#define ST_SAVE_SLOT_BYTES (ST_SAVE_HEADER_BYTES + ST_SAVE_CORE_BYTES)
#define ST_SAVE_RAM_BANK_BYTES 8192u
#define ST_SAVE_SCORE_ENTRY_BYTES (ST_SCORE_MAX_NAME + 1u + 1u + 1u + 2u + 4u)
#define ST_SAVE_SCORE_BYTES (ST_SCORE_HIGHSCORES * ST_SAVE_SCORE_ENTRY_BYTES)
#define ST_SAVE_SERVICE_BYTES 9u
#define ST_SAVE_SERVICES_OFFSET (2u*(ST_SAVE_SLOT_BYTES+ST_SAVE_SCORE_BYTES))
#define ST_SAVE_CAMPAIGN_BYTES (4u+2u*ST_CAMPAIGN_BASE_CONTRACTS)
#define ST_SAVE_CAMPAIGNS_OFFSET (ST_SAVE_SERVICES_OFFSET+2u*ST_SAVE_SERVICE_BYTES)
#define ST_SAVE_EXPANSION_BYTES (2u*(ST_CAMPAIGN_CONTRACTS-ST_CAMPAIGN_BASE_CONTRACTS)+ST_CAMPAIGN_ROUTE_SITES+ST_CAMPAIGN_CHAINS+1u)
#define ST_SAVE_EXPANSIONS_OFFSET (ST_SAVE_CAMPAIGNS_OFFSET+2u*ST_SAVE_CAMPAIGN_BYTES)
#define ST_SAVE_PREFERENCES_BYTES 5u
#define ST_SAVE_PREFERENCES_OFFSET (ST_SAVE_RAM_BANK_BYTES-2u*ST_SAVE_PREFERENCES_BYTES)
typedef char st_save_two_slots_fit[(ST_SAVE_EXPANSIONS_OFFSET+2u*ST_SAVE_EXPANSION_BYTES <= ST_SAVE_PREFERENCES_OFFSET) ? 1 : -1];
enum { ST_SAVE_EMPTY, ST_SAVE_ACTIVE, ST_SAVE_RESULT };
enum { ST_PREF_MUTE=1u, ST_PREF_NO_MUSIC=2u, ST_PREF_REDUCED_MOTION=4u };
/* Validates the core of any supported format. */
uint8_t st_save_slot_valid(const volatile uint8_t *slot, uint32_t *sequence) ST_SAVE_BANKED;
uint8_t st_save_has_slots(const volatile uint8_t *ram) ST_SAVE_BANKED;
uint8_t st_save_status_slots(const volatile uint8_t *ram) ST_SAVE_BANKED;
uint8_t st_save_load_slots(STGame *g, const volatile uint8_t *ram) ST_SAVE_BANKED;
uint8_t st_save_load_scores_slots(STHighScores *scores, const volatile uint8_t *ram) ST_SAVE_BANKED;
/* With no scores argument, retain the latest committed rankings. */
void st_save_store_profile_slots(volatile uint8_t *ram, const STGame *g,
                                 const STHighScores *scores) ST_SAVE_BANKED;
void st_save_store_slots(volatile uint8_t *ram, const STGame *g) ST_SAVE_BANKED;
/* Independent from career slots so a control setting can be saved at the title. */
uint8_t st_save_load_preferences(const volatile uint8_t *ram) ST_SAVE_BANKED;
void st_save_store_preferences(volatile uint8_t *ram,uint8_t flags) ST_SAVE_BANKED;
#endif
