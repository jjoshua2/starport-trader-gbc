#ifndef STARPORT_SRAM_GB_H
#define STARPORT_SRAM_GB_H
#include "save_codec.h"
/* A logical career owns one complete 8 KiB RAM bank, with two CRC copies. */
void st_sram_restore_selected_slot(void);
uint8_t st_sram_select_slot(uint8_t slot);
uint8_t st_sram_selected_slot(void);
/* Global accessibility/presentation settings; separate from career rules. */
#define ST_SETTINGS_SOUND 1u
#define ST_SETTINGS_MUSIC 2u
#define ST_SETTINGS_REDUCED_MOTION 4u
#define ST_SETTINGS_DEFAULT (ST_SETTINGS_SOUND|ST_SETTINGS_MUSIC)
#define ST_SRAM_SETTINGS_OFFSET (ST_SAVE_RAM_BANK_BYTES-2u)
uint8_t st_sram_load_settings(void) __banked;
void st_sram_save_settings(uint8_t flags) __banked;
uint8_t st_sram_slot_summary(uint8_t slot,char name[ST_SCORE_MAX_NAME+1u],uint16_t *days);
void st_sram_load_all_scores(STHighScores *scores);
uint8_t st_sram_load_legacy_entry(STLegacyEntry *entry,uint8_t position);
uint8_t st_sram_load(STGame *g);
uint8_t st_sram_load_scores(STHighScores *scores);
uint8_t st_sram_load_progress(STProfileProgress *progress);
uint8_t st_sram_save_status(void);
/* Only continuous combat uses these hidden, single-career transactions. */
uint8_t st_auto_prepare_round(STGame *g,STHighScores *scores,uint8_t action,
                              uint8_t *feedback) __banked;
uint8_t st_sram_publish_prepared(uint8_t index) __banked;
uint8_t st_sram_cancel_prepared(STGame *g,STHighScores *scores) __banked;
void st_sram_save(const STGame *g);
void st_sram_save_profile(const STGame *g, const STHighScores *scores);
#endif
