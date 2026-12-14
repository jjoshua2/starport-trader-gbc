/* Achievement-enabled game integration (review build). GPL-2.0-or-later */
#ifndef ST_ACHIEVEMENT_LIVE_H
#define ST_ACHIEVEMENT_LIVE_H
#include "save_codec.h"
#include "achievement_ui.h"
#ifdef ST_ACHIEVEMENT_REVIEW
uint8_t st_ach_live_load(STGame *g) ST_ACH_BANKED;
void st_ach_live_start(const STGame *g) ST_ACH_BANKED;
/* Limits read only from the selected player's committed profile. */
uint8_t st_ach_live_budget(uint8_t *max_difficulty) ST_ACH_BANKED;
/* Transient setup choices: bit positions 3..6 map to scenario bits 0..3.
 * Preview reads the selected committed profile but never writes a discovery. */
enum { ST_SETUP_CLASSIC,ST_SETUP_HARD_PLUS,ST_SETUP_IMP_PLUS,ST_SETUP_WARZONE,
       ST_SETUP_EMBARGO,ST_SETUP_POLICE,ST_SETUP_NETWORK,ST_SETUP_CHOICE_COUNT };
uint8_t st_ach_live_setup_options(uint8_t *max_difficulty,uint8_t *choices) ST_ACH_BANKED;
uint8_t st_ach_setup_next(uint8_t choices,uint8_t current,uint8_t right) ST_ACH_BANKED;
uint8_t st_ach_live_setup_preview(uint8_t choice,uint32_t seed,uint8_t *scenario) ST_ACH_BANKED;
static inline uint8_t st_ach_setup_mode(uint8_t choice){
    return choice==ST_SETUP_HARD_PLUS?2u:choice==ST_SETUP_IMP_PLUS?3u:choice?1u:0u;
}
static inline uint8_t st_ach_setup_level(uint8_t choice,uint8_t level){
    return choice==ST_SETUP_HARD_PLUS?3u:choice==ST_SETUP_IMP_PLUS?4u:level;
}
uint8_t st_ach_live_create(STGame *g,uint32_t seed,uint8_t difficulty,
    const uint8_t skills[4],const char *name) ST_ACH_BANKED;
uint8_t st_ach_live_create_mode(STGame *g,uint32_t seed,uint8_t difficulty,
    const uint8_t skills[4],const char *name,uint8_t mode,uint8_t scenario) ST_ACH_BANKED;
uint8_t st_ach_live_finish(STGame *g,STHighScores *scores,uint8_t ending) ST_ACH_BANKED;
void st_ach_draw_ng_rankings(void) ST_ACH_BANKED;
uint8_t st_ach_live_save(const STGame *g,const STHighScores *scores) ST_ACH_BANKED;
uint8_t st_ach_live_trade(STGame *g,uint8_t good,uint16_t quantity,uint8_t sell) ST_ACH_BANKED;
/* Real command wrappers: preserve the engine's result and use only accepted evidence. */
uint8_t st_ach_live_travel(STGame *g,uint8_t target,uint8_t jump,uint8_t dismiss) ST_ACH_BANKED;
uint8_t st_ach_live_ship(STGame *g,uint8_t ship,uint8_t keep) ST_ACH_BANKED;
uint8_t st_ach_live_equip(STGame *g,uint8_t category,uint8_t item) ST_ACH_BANKED;
uint8_t st_ach_live_dump(STGame *g,uint8_t good,uint16_t quantity) ST_ACH_BANKED;
uint8_t st_ach_live_pod(STGame *g) ST_ACH_BANKED;
uint8_t st_ach_live_news(STGame *g) ST_ACH_BANKED;
uint32_t st_ach_live_repay(STGame *g,uint32_t amount) ST_ACH_BANKED;
uint8_t st_ach_live_quest(STGame *g) ST_ACH_BANKED;
uint8_t st_ach_live_encounter(STGame *g,uint8_t action) ST_ACH_BANKED;
uint8_t st_ach_live_orbit_trade(STGame *g,uint8_t action,uint8_t good,uint16_t quantity) ST_ACH_BANKED;
uint8_t st_ach_live_jettison(STGame *g,uint8_t good,uint16_t quantity) ST_ACH_BANKED;
uint8_t st_ach_live_plunder(STGame *g,uint8_t good,uint16_t quantity) ST_ACH_BANKED;
/* Prepared auto rounds are private until the actual reveal boundary. */
uint8_t st_ach_live_prepare_encounter(STGame *g,uint8_t action) ST_ACH_BANKED;
void st_ach_live_commit_encounter(STGame *g) ST_ACH_BANKED;
void st_ach_live_cancel_encounter(void) ST_ACH_BANKED;
/* Only NEW announces an award; FAILED remains retryable and publishes no flags.
 * ALREADY also covers an award in a valid CRC record without a journal token. */
enum { ST_ACH_TRAINING_FAILED=0,ST_ACH_TRAINING_NEW=1,ST_ACH_TRAINING_ALREADY=2 };
uint8_t st_ach_live_training(void) ST_ACH_BANKED;
void st_ach_live_view(STAchView *view,const STGame *g) ST_ACH_BANKED;
void st_ach_live_browse(const STGame *g) ST_ACH_BANKED;
/* Paid news carries the offer at home and the NG+ outcome anywhere. The
 * quest log remains available after reading, even away from that port. */
/* The published offer stays off the map until the player accepts it. */
uint8_t st_front_legacy_busy(void) ST_ACH_BANKED;
uint8_t st_ach_live_legacy_target(const STGame *g,uint8_t *report) ST_ACH_BANKED;
uint8_t st_ach_live_legacy_available(const STGame *g,uint8_t from_news) ST_ACH_BANKED;
uint8_t st_ach_live_legacy_open(const STGame *g,uint8_t from_news) ST_ACH_BANKED;
uint8_t st_ach_live_legacy_view(const STGame *g,STLegacyAssignment *out) ST_ACH_BANKED;
uint8_t st_ach_live_legacy_paid(void) ST_ACH_BANKED;
uint8_t st_ach_live_legacy_blocked(const STGame *g) ST_ACH_BANKED;
uint8_t st_ach_live_legacy_result(void) ST_ACH_BANKED;
uint8_t st_ach_live_legacy_action(STGame *g) ST_ACH_BANKED;
void st_ach_draw_legacy(const STGame *g) ST_ACH_BANKED;
/* Quiet-time notification controller. No SRAM or game mutation per frame.
 * Only the displayed, durably earned batch is eligible for acknowledgment. */
#define ST_ACH_NOTICE_QUIET 30u
typedef struct { STAchToast toast; uint8_t quiet; } STAchNotice;
enum { ST_ACH_NOTICE_NONE, ST_ACH_NOTICE_SHOW, ST_ACH_NOTICE_RESTORE, ST_ACH_NOTICE_ACK };
uint8_t st_ach_live_notice_step(STAchNotice *notice,STAchView *view,uint8_t safe) ST_ACH_BANKED;
/* Only run on a committed result after any interlude. */
void st_ach_result_notice_gb(const STGame *g,uint8_t keys) ST_ACH_BANKED;
/* Full-scene landed port only; restore the HUD before dispatching input.
 * Returns one when a completed batch requires the normal dirty-save timer. */
uint8_t st_ach_live_notice_gb(const STGame *g,uint8_t safe) ST_ACH_BANKED;
#endif
#endif
