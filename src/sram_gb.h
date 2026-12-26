#ifndef STARPORT_SRAM_GB_H
#define STARPORT_SRAM_GB_H
#include "save_codec.h"
/* A logical career owns one complete 8 KiB RAM bank, with two CRC copies. */
void st_sram_restore_selected_slot(void) __banked;
uint8_t st_sram_select_slot(uint8_t slot) __banked;
uint8_t st_sram_selected_slot(void) __nonbanked;
/* Global accessibility/presentation settings; separate from career rules. */
#define ST_SETTINGS_SOUND 1u
#define ST_SETTINGS_MUSIC 2u
#define ST_SETTINGS_REDUCED_MOTION 4u
#define ST_SETTINGS_DEFAULT (ST_SETTINGS_SOUND|ST_SETTINGS_MUSIC)
#define ST_SRAM_SETTINGS_OFFSET (ST_SAVE_RAM_BANK_BYTES-2u)
uint8_t st_sram_load_settings(void) __banked;
void st_sram_save_settings(uint8_t flags) __banked;
uint8_t st_sram_result_best(void) __banked;
uint8_t st_sram_slot_summary(uint8_t slot,char name[ST_SCORE_MAX_NAME+1u],uint16_t *days) __banked;
void st_sram_load_all_scores(STHighScores *scores) __banked;
uint8_t st_sram_load_legacy_entry(STLegacyEntry *entry,uint8_t position) __banked;
#ifdef ST_ACHIEVEMENT_SAVE_LAB
/* Always use the selected player and the combined CRC transaction.
 * A save must name the originating player; stale selections are refused. */
#ifdef ST_ACHIEVEMENT_REVIEW
uint8_t st_sram_frontier_menu(STFrontierRecord *out) __banked;
#endif
uint8_t st_sram_load_achievement_profile(STGame *g,STAchievementState *achievement) __banked;
uint8_t st_sram_save_achievement_profile(uint8_t expected_slot,const STGame *g,const STHighScores *scores,STAchievementState *achievement) __banked;
/* Atomic, profile-local Flight School journal outside both career records.
 * This sandbox completion is independent of any current career. Success
 * requires reading the token back from the selected cartridge RAM bank. */
#define ST_SRAM_TRAINING_OFFSET (ST_SAVE_RAM_BANK_BYTES-3u)
uint8_t st_sram_has_training(void) __banked;
uint8_t st_sram_training_complete(uint8_t expected_slot) __banked;
/* Passive title/profile read; not a substitute for semantic resume recovery. */
uint8_t st_sram_read_achievements(STAchievementState *achievement) __banked;
uint8_t st_sram_load_ng_scores(STNGScores *scores) __banked;
uint8_t st_sram_offer_legacy(uint8_t expected_slot,STAchievementState *achievement,const STGame *g) __banked;
#else
uint8_t st_sram_load(STGame *g) __banked;
uint8_t st_sram_save(const STGame *g) __banked;
uint8_t st_sram_save_profile(const STGame *g, const STHighScores *scores) __banked;
#endif
uint8_t st_sram_load_scores(STHighScores *scores) __banked;
uint8_t st_sram_load_progress(STProfileProgress *progress) __banked;
uint8_t st_sram_load_status_scores(STHighScores *scores) __banked;
#endif
