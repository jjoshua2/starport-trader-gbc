/* Host-only achievement prototype. SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_ACHIEVEMENT_LAB_H
#define ST_ACHIEVEMENT_LAB_H
#ifdef __SDCC
#error Achievement lab is not part of the v1 cartridge
#endif
#include "game.h"
#define ST_ACH_MASK_BYTES 8u
#define ST_ACH_COUNT 64u
#define ST_ACH_MOONSHOT_DAYS 200u
enum {
#define ST_ACH(id,symbol,title,requirement,hidden,story) ST_ACH_##symbol=id,
#include "achievement_catalog.def"
#undef ST_ACH
};
typedef struct { const char *title,*requirement; uint8_t hidden,story; } STAchievementInfo;
extern const STAchievementInfo st_ach_catalog[ST_ACH_COUNT];
enum { ST_LEGACY_NONE, ST_LEGACY_OFFER, ST_LEGACY_ACCEPTED, ST_LEGACY_REPORT, ST_LEGACY_DONE };
typedef struct {
    char name[ST_SCORE_MAX_NAME+1u];
    uint8_t fact,ending,origin,target,phase,read;
} STLegacyAssignment;
typedef struct {
    uint8_t profile[ST_ACH_MASK_BYTES],career[ST_ACH_MASK_BYTES],new_this_career[ST_ACH_MASK_BYTES];
    uint8_t acknowledged[ST_ACH_MASK_BYTES]; /* durable once a safe-port toast is shown */
    STLegacyAssignment assignment;
    int64_t net_port_margin;
    uint16_t purchased_models,career_models,pirate_victories;
    uint8_t pending_wormhole,mode,modifier_mask,mode_difficulty;
    uint8_t discovered_core,scenario_best[4];
    uint8_t cargo_proof; /* bits 0/1: unchanged Blasters/Crystals from a known departure */
    uint8_t starting_budget,opponent_destroyed; /* immutable accepted start; sticky destruction */
} STAchievementState;
/* Three masks + signed little-endian margin + three 16-bit counters + flag.
 * No native padding or compiler-dependent struct bytes in the trailer. */
#define ST_ACH_STATE_BYTES (4u*ST_ACH_MASK_BYTES+8u+6u+1u+ST_SCORE_MAX_NAME+1u+6u+3u+5u+3u)
#define ST_ACH_CORE_SCENARIOS 7u
#define ST_ACH_BONUS_NETWORK 8u
uint8_t st_ach_max_budget(uint16_t moon_wins);
/* Profile-only award from authoritative committed moon-victory progress. */
void st_ach_sync_progress(STAchievementState *s,uint16_t moon_wins);
/* Verified transition into DRILL COMPLETE; caller commits the selected profile. */
void st_ach_training_complete(STAchievementState *s);
unsigned st_ach_completion_progress(const STAchievementState *s,unsigned *goal);
uint8_t st_ach_available_scenarios(const STAchievementState *s,uint16_t moon_wins);
uint8_t st_ach_discovery_offer(const STAchievementState *s,uint16_t moon_wins,uint32_t seed);
/* Pure staging: commit the returned candidate with the actual new game, or
 * discard it on cancel. Calibration st_ach_mode bypasses access gates. */
uint8_t st_ach_prepare_career(const STAchievementState *s,STAchievementState *out,
    uint16_t moon_wins,uint8_t mode,uint8_t scenario,uint8_t difficulty,uint8_t budget,uint32_t seed);
/* Mode codes mirror the isolated challenge runner. Set only at new career. */
uint8_t st_ach_mode(STAchievementState *s,uint8_t mode,uint8_t mask,uint8_t difficulty);
uint8_t st_ach_state_valid(const STAchievementState *s);
uint8_t st_ach_equal(const STAchievementState *a,const STAchievementState *b);
void st_ach_encode(volatile uint8_t *dst,const STAchievementState *s);
uint8_t st_ach_decode(STAchievementState *s,const volatile uint8_t *src);
void st_ach_ship(STAchievementState *s,uint8_t ship);
void st_ach_depart(STAchievementState *s,const STGame *before,uint8_t destination);
typedef struct {
    char name[ST_SCORE_MAX_NAME+1u];
    uint8_t facts[ST_ACH_MASK_BYTES],new_facts[ST_ACH_MASK_BYTES],ending;
} STAchievementStory;
uint8_t st_ach_has(const uint8_t *mask,unsigned id);
/* Caller must supply a verified gameplay event. Only verified catalog events may be awarded.
 * Returns one only on the first lifetime award. */
uint8_t st_ach_record(STAchievementState *state,unsigned id);
void st_ach_begin(STAchievementState *state);
/* Call once on the successfully created game, before any gameplay. */
uint8_t st_ach_capture_start(STAchievementState *state,const STGame *g,uint8_t selected_budget);
void st_ach_sale(STAchievementState *state,const STGame *before,const STGame *after,uint8_t good);
/* After every accepted action, after recording a port sale if any.
 * departed is true only for accepted travel/jump; sold_good=ST_GOODS otherwise. */
void st_ach_cargo_transition(STAchievementState *state,const STGame *before,const STGame *after,
    uint8_t departed,uint8_t sold_good);
void st_ach_quest(STAchievementState *state,uint8_t accepted_event);
void st_ach_encounter(STAchievementState *state,const STGame *before,uint8_t outcome,const STEncounterEvidence *evidence);
void st_ach_observe(STAchievementState *state,const STGame *g);
void st_ach_story(const STAchievementState *state,const STGame *g,STAchievementStory *out);
uint8_t st_ach_story_valid(const STAchievementStory *story);
uint8_t st_legacy_assignment_valid(const STLegacyAssignment *q);
const char *st_ach_title(const uint8_t *profile,unsigned id);
const char *st_ach_requirement(const uint8_t *profile,unsigned id);
#endif
