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
#define ST_SAVE_VERSION 21u
#define ST_SAVE_RARE_VERSION 20u
#define ST_SAVE_TONIC_VERSION 19u
#define ST_SAVE_EXPERIMENT_VERSION 18u
#define ST_SAVE_SCARAB_VERSION 17u
#define ST_SAVE_BOSS_VERSION 16u
#define ST_SAVE_LOTTERY_VERSION 15u
#define ST_SAVE_QUOTE_BITS_VERSION 14u
#define ST_SAVE_CARGO_QUEST_VERSION 13u
#define ST_SAVE_WILD_VERSION 12u
#define ST_SAVE_MERC_VERSION 11u
#define ST_SAVE_QUEST_EXTRA_VERSION 10u
#define ST_SAVE_NEWS_VERSION 9u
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
#define ST_SAVE_CAMPAIGN_OFFSET (ST_SAVE_SERVICES_OFFSET+2u*ST_SAVE_SERVICE_BYTES)
#define ST_SAVE_CAMPAIGN_BYTES (ST_CAMPAIGN_LOCATIONS+3u)
typedef char st_save_campaign_size[(sizeof(STCampaign)==ST_SAVE_CAMPAIGN_BYTES) ? 1 : -1];
#define ST_SAVE_NEWS_OFFSET (ST_SAVE_CAMPAIGN_OFFSET+2u*ST_SAVE_CAMPAIGN_BYTES)
#define ST_SAVE_QUEST_EXTRA_OFFSET (ST_SAVE_NEWS_OFFSET+2u)
#define ST_SAVE_QUEST_EXTRA_BYTES 4u
typedef char st_save_extra_size[(sizeof(STCampaignExtra)==ST_SAVE_QUEST_EXTRA_BYTES) ? 1 : -1];
#define ST_SAVE_MERC_OFFSET (ST_SAVE_QUEST_EXTRA_OFFSET+2u*ST_SAVE_QUEST_EXTRA_BYTES)
#define ST_SAVE_MERC_BYTES (ST_MERCENARIES*3u+ST_MERC_SLOTS)
typedef char st_save_merc_size[(sizeof(STMercenaryRoster)==ST_SAVE_MERC_BYTES) ? 1 : -1];
#define ST_SAVE_WILD_OFFSET (ST_SAVE_MERC_OFFSET+2u*ST_SAVE_MERC_BYTES)
#define ST_SAVE_WILD_BYTES 4u
typedef char st_save_wild_size[(sizeof(STWildQuest)==ST_SAVE_WILD_BYTES)?1:-1];
#define ST_SAVE_CARGO_QUEST_OFFSET (ST_SAVE_WILD_OFFSET+2u*ST_SAVE_WILD_BYTES)
#define ST_SAVE_CARGO_QUEST_BYTES 11u
typedef char st_save_cargo_quest_size[(sizeof(STCargoQuests)==ST_SAVE_CARGO_QUEST_BYTES) ? 1 : -1];
#define ST_SAVE_QUOTE_BITS_OFFSET (ST_SAVE_CARGO_QUEST_OFFSET+2u*ST_SAVE_CARGO_QUEST_BYTES)
#define ST_SAVE_QUOTE_BITS_BYTES 2u
#define ST_SAVE_LOTTERY_OFFSET (ST_SAVE_QUOTE_BITS_OFFSET+2u*ST_SAVE_QUOTE_BITS_BYTES)
#define ST_SAVE_BOSS_OFFSET (ST_SAVE_LOTTERY_OFFSET+2u)
#define ST_SAVE_BOSS_BYTES 6u
#define ST_SAVE_SCARAB_OFFSET (ST_SAVE_BOSS_OFFSET+2u*ST_SAVE_BOSS_BYTES)
#define ST_SAVE_SCARAB_BYTES 3u
#define ST_SAVE_EXPERIMENT_OFFSET (ST_SAVE_SCARAB_OFFSET+2u*ST_SAVE_SCARAB_BYTES)
#define ST_SAVE_EXPERIMENT_BYTES 4u
#define ST_SAVE_RARE_OFFSET (ST_SAVE_EXPERIMENT_OFFSET+2u*ST_SAVE_EXPERIMENT_BYTES)
#define ST_SAVE_RARE_EXTRA_OFFSET (ST_SAVE_RARE_OFFSET+2u)
#define ST_SAVE_RARE_EXTRA_BYTES 2u
#define ST_SAVE_VISITED_OFFSET (ST_SAVE_RARE_EXTRA_OFFSET+2u*ST_SAVE_RARE_EXTRA_BYTES)
#define ST_SAVE_VISITED_BYTES ((ST_SYSTEMS+7u)/8u)
typedef char st_save_two_slots_fit[(ST_SAVE_VISITED_OFFSET+2u*ST_SAVE_VISITED_BYTES <= ST_SAVE_RAM_BANK_BYTES) ? 1 : -1];
enum { ST_SAVE_EMPTY, ST_SAVE_ACTIVE, ST_SAVE_RESULT };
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
#endif
