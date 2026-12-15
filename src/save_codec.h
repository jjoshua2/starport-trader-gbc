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
#ifdef ST_ACHIEVEMENT_SAVE_LAB
/* Achievement review format; incompatible with the ordinary pre-release format. */
#include "achievement_state.h"
#define ST_SAVE_VERSION 0xaa1cu
/* Classic, four scenario modifiers and Impossible+, each with and without bonus points. */
#define ST_BEST_RULES 12u
#define ST_SAVE_ACH_BYTES (ST_ACH_STATE_BYTES+ST_LEGACY_ENTRIES*2u*ST_ACH_MASK_BYTES)
#define ST_SAVE_NG_ROWS ST_SCORE_HIGHSCORES
#define ST_SAVE_NG_ENTRY_BYTES (ST_SAVE_SCORE_ENTRY_BYTES+3u)
#define ST_SAVE_NG_BYTES (ST_SAVE_NG_ROWS*ST_SAVE_NG_ENTRY_BYTES)
#else
#define ST_SAVE_VERSION 19u /* Dedicated lifetime counters outside the career extension. */
#define ST_BEST_RULES 1u
#define ST_SAVE_ACH_BYTES 0u
#define ST_SAVE_NG_ROWS 0u
#define ST_SAVE_NG_BYTES 0u
#endif
#define ST_SAVE_HEADER_BYTES 14u
/* Full world snapshots: preserve all non-stock fields and all 16-bit
 * quantities. Every world has ten low bytes. A sparse, fixed high-byte
 * extension stores seven (world index, ten high bytes) records.
 * Normal play can have at most six nonzero restocking countdowns after
 * a voyage: one departure resets to 3+difficulty (max 7), then all
 * countdowns tick. Initial/restocked quantities <=95, buying only lowers
 * them, selling does not replenish stock, so only active worlds can
 * exceed 255. Seven records allow one extra row defensively. */
#define ST_SAVE_WORLD_PREFIX_BYTES offsetof(STSystem,stock)
#define ST_SAVE_WORLD_BYTES (ST_SAVE_WORLD_PREFIX_BYTES+ST_GOODS)
#define ST_SAVE_WORLD_RAW_BYTES (ST_SYSTEMS*sizeof(STSystem))
#define ST_SAVE_WORLD_BLOCK_BYTES (ST_SYSTEMS*ST_SAVE_WORLD_BYTES)
#define ST_SAVE_STOCK_OVERFLOW_ROWS (3u+ST_DIFFICULTIES-1u)
#define ST_SAVE_STOCK_OVERFLOW_ROW_BYTES (1u+ST_GOODS)
#define ST_SAVE_STOCK_OVERFLOW_BYTES (ST_SAVE_STOCK_OVERFLOW_ROWS*ST_SAVE_STOCK_OVERFLOW_ROW_BYTES)
#define ST_SAVE_STOCK_SAVINGS (ST_SAVE_WORLD_RAW_BYTES-ST_SAVE_WORLD_BLOCK_BYTES-ST_SAVE_STOCK_OVERFLOW_BYTES)
#define ST_SAVE_GAME_BYTES (sizeof(STGame)-ST_SAVE_STOCK_SAVINGS)
/* The raw tail starts immediately after the system array, including any
 * ABI padding, wormholes, RNG and all remaining game fields. */
typedef char st_save_world_prefix_layout[(offsetof(STGame,galaxy)==0u && offsetof(STGalaxy,systems)==0u &&
    sizeof(STSystem)==ST_SAVE_WORLD_PREFIX_BYTES+2u*ST_GOODS)?1:-1];
typedef char st_save_stock_savings_check[(ST_SAVE_STOCK_SAVINGS==1123u)?1:-1];
#define ST_SAVE_SCORE_ENTRY_BYTES (ST_SCORE_MAX_NAME + 1u + 1u + 1u + 2u + 4u)
#define ST_SAVE_SCORE_BYTES (ST_SCORE_HIGHSCORES * ST_SAVE_SCORE_ENTRY_BYTES)
/* Stable little-endian profile: original completion statistics, reserved
 * unlock flags, moon-victory count, history count and 5 difficulty win counters.
 * Unlike STGame, this block survives starting another career.
 * Only moon victories qualify for future NG+; ordinary rankings are separate. */
#define ST_SAVE_PROGRESS_BYTES 12u
#define ST_PROFILE_DEFEAT (1u<<ST_SCORE_KILLED)
#define ST_PROFILE_RETIRED (1u<<ST_SCORE_RETIRED)
#define ST_PROFILE_MOON (1u<<ST_SCORE_MOON)
typedef struct {
    uint16_t completed;
    uint8_t endings,unlock_flags;
    uint16_t moon_victories;
    uint8_t legacy_count,wins_by_level[5];
} STProfileProgress;
/* Five latest victorious/lost captains, newest first. Never store retirement.
 * A 20-byte name, ending/world, packed standing/difficulty/ship, then
 * 16-bit reputation, days, completed-career sequence (saturating), and an
 * eight-bit mask of unambiguous quest achievements. No archive in WRAM.
 * Standing describes the final record, NOT membership or a lifetime role. */
#define ST_LEGACY_NEUTRAL 0u
#define ST_LEGACY_OUTLAW 1u
#define ST_LEGACY_DEFENDER 2u
#define ST_LEGACY_MONSTER (1u<<0)
#define ST_LEGACY_DRAGONFLY (1u<<1)
#define ST_LEGACY_SCARAB (1u<<2)
#define ST_LEGACY_GEMULON (1u<<3)
#define ST_LEGACY_REACTOR (1u<<4)
#define ST_LEGACY_JAREK (1u<<5)
#define ST_LEGACY_WILD (1u<<6)
#define ST_LEGACY_EXPERIMENT (1u<<7)
typedef char st_legacy_ship_difficulty_fit[(ST_BUYABLE_SHIPS*ST_DIFFICULTIES<=64u)?1:-1];
#define ST_LEGACY_ENTRIES 5u
#define ST_LEGACY_ENTRY_BYTES 29u
#define ST_SAVE_LEGACY_BYTES (ST_LEGACY_ENTRIES*ST_LEGACY_ENTRY_BYTES)
typedef struct {
    char name[ST_SCORE_MAX_NAME+1u];
    uint8_t ending,world,difficulty,ship,standing,achievements;
    uint16_t reputation,days,career_sequence;
} STLegacyEntry;
/* Persist the announcement alongside the table so a replay can show the
 * original comparison even after the best itself has been replaced. */
enum { ST_BEST_NONE, ST_BEST_FIRST, ST_BEST_NEW, ST_BEST_TIED };
#define ST_SAVE_BEST_BYTES (1u+4u*ST_DIFFICULTIES*ST_BEST_RULES)
#define ST_SAVE_BEST_OFFSET(index) (ST_SAVE_LEGACY_OFFSET(index)+ST_SAVE_LEGACY_BYTES+ST_SAVE_ACH_BYTES+ST_SAVE_NG_BYTES)
uint8_t st_save_result_best(const volatile uint8_t *ram) ST_SAVE_BANKED;
#define ST_SAVE_PAYLOAD_BYTES (ST_SAVE_GAME_BYTES+ST_SAVE_SCORE_BYTES+ST_SAVE_PROGRESS_BYTES+ST_SAVE_LEGACY_BYTES+ST_SAVE_ACH_BYTES+ST_SAVE_NG_BYTES+ST_SAVE_BEST_BYTES)
#define ST_SAVE_SLOT_BYTES (ST_SAVE_HEADER_BYTES+ST_SAVE_PAYLOAD_BYTES)
#define ST_SAVE_RAM_BANK_BYTES 8192u
#define ST_SAVE_RAM_BANKS 4u
/* Every physical SRAM bank is one independent player career. */
#define ST_SAVE_CAREERS ST_SAVE_RAM_BANKS
#define ST_SAVE_RAM_BYTES (ST_SAVE_RAM_BANKS*ST_SAVE_RAM_BANK_BYTES)
/* Use only for fields in the raw tail (after the systems array). */
#define ST_SAVE_FIELD_OFFSET(index,field) ((index)*ST_SAVE_SLOT_BYTES+ST_SAVE_HEADER_BYTES+offsetof(STGame,field)-ST_SAVE_STOCK_SAVINGS)
#define ST_SAVE_SCORE_OFFSET(index) ((index)*ST_SAVE_SLOT_BYTES+ST_SAVE_HEADER_BYTES+ST_SAVE_GAME_BYTES)
#define ST_SAVE_PROGRESS_OFFSET(index) (ST_SAVE_SCORE_OFFSET(index)+ST_SAVE_SCORE_BYTES)
#define ST_SAVE_LEGACY_OFFSET(index) (ST_SAVE_PROGRESS_OFFSET(index)+ST_SAVE_PROGRESS_BYTES)
#ifdef ST_ACHIEVEMENT_SAVE_LAB
#define ST_SAVE_ACH_OFFSET(index) (ST_SAVE_LEGACY_OFFSET(index)+ST_SAVE_LEGACY_BYTES)
#define ST_SAVE_NG_OFFSET(index) (ST_SAVE_ACH_OFFSET(index)+ST_SAVE_ACH_BYTES)
#endif
typedef char st_save_two_slots_fit[(2u*ST_SAVE_SLOT_BYTES <= ST_SAVE_RAM_BANK_BYTES) ? 1 : -1];
enum { ST_SAVE_EMPTY, ST_SAVE_ACTIVE, ST_SAVE_RESULT };
/* Lightweight title-menu summary; no full STGame allocation or restore. */
uint8_t st_save_summary_slots(const volatile uint8_t *ram,char name[ST_SCORE_MAX_NAME+1u],uint16_t *days) ST_SAVE_BANKED;
/* Read-only retained full-name collision check, case-insensitive. */
uint8_t st_save_name_used_slots(const volatile uint8_t *ram,const char *name) ST_SAVE_BANKED;
/* Validates the complete current slot, including its rankings. */
uint8_t st_save_slot_valid(const volatile uint8_t *slot, uint32_t *sequence) ST_SAVE_BANKED;
uint8_t st_save_has_slots(const volatile uint8_t *ram) ST_SAVE_BANKED;
uint8_t st_save_status_slots(const volatile uint8_t *ram) ST_SAVE_BANKED;
/* Read-only strict decoder; does not select an alternate semantic record. */
uint8_t st_save_load_slots(STGame *g, const volatile uint8_t *ram) ST_SAVE_BANKED;
enum { ST_RESTORE_FAILED, ST_RESTORE_OK, ST_RESTORE_RECOVERED };
/* Explicit mutable resume/replacement path. On successful semantic fallback
 * retire only the bad record, so rankings/history and future writes agree.
 * On failure neither record is changed. A passive status scan never repairs. */
uint8_t st_save_recover_slots(STGame *g, volatile uint8_t *ram) ST_SAVE_BANKED;
/* Read-only title status and rankings from one CRC-selected record.
 * Returns ST_SAVE_EMPTY/ACTIVE/RESULT; zeroes scores for an empty bank. */
uint8_t st_save_load_status_scores_slots(STHighScores *scores, const volatile uint8_t *ram) ST_SAVE_BANKED;
uint8_t st_save_load_scores_slots(STHighScores *scores, const volatile uint8_t *ram) ST_SAVE_BANKED;
/* Independent of the top three scores: record every completed career once.
 * Return 0 and a zero profile if no compatible slot exists. */
uint8_t st_save_load_progress_slots(STProfileProgress *progress,const volatile uint8_t *ram) ST_SAVE_BANKED;
#ifdef ST_ACHIEVEMENT_REVIEW
uint8_t st_save_frontier_menu(STFrontierRecord *out,const volatile uint8_t *ram) ST_SAVE_BANKED;
#endif
/* Read one archived captain, without allocating a complete archive. */
uint8_t st_save_load_legacy_entry(STLegacyEntry *entry,const volatile uint8_t *ram,uint8_t position) ST_SAVE_BANKED;
/* With no scores argument, retain the latest committed rankings.
 * Progress always carries forward and is committed atomically with the result. */
#ifdef ST_ACHIEVEMENT_SAVE_LAB
/* Explicit achievement snapshot, written inside the same CRC transaction.
 * The private writer updates the supplied state only after publication,
 * including any profile award derived from the committed moon count.
 * Read after successful game load/recovery, not before semantic fallback. */
uint8_t st_save_load_achievements(STAchievementState *out,const volatile uint8_t *ram) ST_SAVE_BANKED;
typedef struct { STHighScore score; uint8_t budget,mode,scenario; } STNGScore;
typedef struct { STNGScore entries[ST_SCORE_HIGHSCORES]; } STNGScores;
uint8_t st_save_load_ng_scores(STNGScores *out,const volatile uint8_t *ram) ST_SAVE_BANKED;
/* Selected career and achievements recover together; clears out on failure. */
uint8_t st_save_recover_achievements(STGame *g,STAchievementState *out,volatile uint8_t *ram) ST_SAVE_BANKED;
uint8_t st_save_load_achievement_story(STAchievementStory *out,const volatile uint8_t *ram,uint8_t position) ST_SAVE_BANKED;
/* Choose a verified prior story from one CRC-selected record, new facts first. */
uint8_t st_save_find_achievement_story(STAchievementStory *out,const volatile uint8_t *ram,const char *name,uint8_t *fact) ST_SAVE_BANKED;
uint8_t st_save_store_achievement_slots(volatile uint8_t *ram,const STGame *g,
                                    const STHighScores *scores,STAchievementState *achievement) ST_SAVE_BANKED;
#else
uint8_t st_save_store_profile_slots(volatile uint8_t *ram, const STGame *g,
                                 const STHighScores *scores) ST_SAVE_BANKED;
uint8_t st_save_store_slots(volatile uint8_t *ram, const STGame *g) ST_SAVE_BANKED;
#endif
#endif
