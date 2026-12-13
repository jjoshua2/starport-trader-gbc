/* Bankable achievement state and accepted-action observer. SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_ACHIEVEMENT_STATE_H
#define ST_ACHIEVEMENT_STATE_H
#ifdef __SDCC
#define ST_ACH_BANKED __banked
#else
#define ST_ACH_BANKED
#endif
#include "game.h"
#include "achievement_catalog.h"
typedef struct { const char *title,*requirement; uint8_t hidden,story; } STAchievementInfo;
#ifndef __SDCC
extern const STAchievementInfo st_ach_catalog[ST_ACH_COUNT];
#endif
enum { ST_LEGACY_NONE, ST_LEGACY_OFFER, ST_LEGACY_ACCEPTED, ST_LEGACY_REPORT, ST_LEGACY_DONE, ST_LEGACY_EXPIRED };
#define ST_LEGACY_JUMPS 3u
typedef struct {
    char name[ST_SCORE_MAX_NAME+1u];
    uint8_t fact,ending,origin,target,phase,read,jumps;
} STLegacyAssignment;
typedef struct {
    uint8_t profile[ST_ACH_MASK_BYTES],career[ST_ACH_MASK_BYTES],new_this_career[ST_ACH_MASK_BYTES];
    uint8_t acknowledged[ST_ACH_MASK_BYTES]; /* durable once a safe-port toast is shown */
    STLegacyAssignment assignment;
    uint32_t margin_lo,margin_hi; /* signed 64-bit two-word total, exact wire format */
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
uint8_t st_ach_max_budget(uint16_t moon_wins) ST_ACH_BANKED;
/* Profile-only award from authoritative committed moon-victory progress. */
void st_ach_sync_progress(STAchievementState *s,uint16_t moon_wins) ST_ACH_BANKED;
/* Verified transition into DRILL COMPLETE; caller commits the selected profile. */
void st_ach_training_complete(STAchievementState *s) ST_ACH_BANKED;
unsigned st_ach_completion_progress(const STAchievementState *s,unsigned *goal) ST_ACH_BANKED;
uint8_t st_ach_available_scenarios(const STAchievementState *s,uint16_t moon_wins) ST_ACH_BANKED;
uint8_t st_ach_discovery_offer(const STAchievementState *s,uint16_t moon_wins,uint32_t seed) ST_ACH_BANKED;
/* Pure staging: commit the returned candidate with the actual new game, or
 * discard it on cancel. Calibration st_ach_mode bypasses access gates. */
uint8_t st_ach_prepare_career(const STAchievementState *s,STAchievementState *out,
    uint16_t moon_wins,uint8_t mode,uint8_t scenario,uint8_t difficulty,uint8_t budget,uint32_t seed) ST_ACH_BANKED;
/* Mode codes mirror the isolated challenge runner. Set only at new career. */
uint8_t st_ach_mode(STAchievementState *s,uint8_t mode,uint8_t mask,uint8_t difficulty) ST_ACH_BANKED;
uint8_t st_ach_state_valid(const STAchievementState *s) ST_ACH_BANKED;
uint8_t st_ach_equal(const STAchievementState *a,const STAchievementState *b) ST_ACH_BANKED;
void st_ach_encode(volatile uint8_t *dst,const STAchievementState *s) ST_ACH_BANKED;
uint8_t st_ach_decode(STAchievementState *s,const volatile uint8_t *src) ST_ACH_BANKED;
void st_ach_ship(STAchievementState *s,uint8_t ship) ST_ACH_BANKED;

typedef struct {
    char name[ST_SCORE_MAX_NAME+1u];
    uint8_t facts[ST_ACH_MASK_BYTES],new_facts[ST_ACH_MASK_BYTES],ending;
} STAchievementStory;
uint8_t st_ach_has(const uint8_t *mask,unsigned id) ST_ACH_BANKED;
/* Caller must supply a verified gameplay event. Only verified catalog events may be awarded.
 * Returns one only on the first lifetime award. */
uint8_t st_ach_record(STAchievementState *state,unsigned id) ST_ACH_BANKED;
void st_ach_begin(STAchievementState *state) ST_ACH_BANKED;
/* Call once on the successfully created game, before any gameplay. */
uint8_t st_ach_capture_start(STAchievementState *state,const STGame *g,uint8_t selected_budget) ST_ACH_BANKED;
/* Capture only the fields needed for a successful command; no full game copy.
 * The caller must commit only the real executed action, never a preview. */
enum { ST_ACH_ACT_OTHER,ST_ACH_ACT_BUY,ST_ACH_ACT_SELL,ST_ACH_ACT_EQUIP,
       ST_ACH_ACT_SHIP,ST_ACH_ACT_WARP,ST_ACH_ACT_JUMP,ST_ACH_ACT_POD,
       ST_ACH_ACT_NEWS,ST_ACH_ACT_REPAY,ST_ACH_ACT_QUEST,ST_ACH_ACT_ENCOUNTER };
typedef struct {
    uint32_t credits,basis[3];
    uint16_t cargo[3];
    uint8_t current,port,action,arg,had_debt,wormhole,event,pirate,bounty;
} STAchAction;
void st_ach_action_capture(STAchAction *out,const STGame *g,uint8_t action,uint8_t arg) ST_ACH_BANKED;
void st_ach_action_commit(STAchievementState *state,const STAchAction *before,const STGame *after,
                          uint8_t accepted,uint8_t outcome,const STEncounterEvidence *evidence) ST_ACH_BANKED;
/* Signed total in two 32-bit words; saturation only at signed 64-bit limits. */
void st_ach_margin_add(STAchievementState *state,uint32_t proceeds,uint32_t cost) ST_ACH_BANKED;
uint16_t st_ach_margin_progress(const STAchievementState *state) ST_ACH_BANKED;
void st_ach_quest(STAchievementState *state,uint8_t accepted_event) ST_ACH_BANKED;
void st_ach_observe(STAchievementState *state,const STGame *g) ST_ACH_BANKED;
void st_ach_story(const STAchievementState *state,const STGame *g,STAchievementStory *out) ST_ACH_BANKED;
uint8_t st_ach_story_valid(const STAchievementStory *story) ST_ACH_BANKED;
uint8_t st_legacy_assignment_valid(const STLegacyAssignment *q) ST_ACH_BANKED;
#ifndef __SDCC
const char *st_ach_title(const uint8_t *profile,unsigned id);
const char *st_ach_requirement(const uint8_t *profile,unsigned id);
#endif
#endif
