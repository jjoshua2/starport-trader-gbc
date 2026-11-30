/* Host-only achievement prototype. SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_ACHIEVEMENT_LAB_H
#define ST_ACHIEVEMENT_LAB_H
#ifdef __SDCC
#error Achievement lab is not part of the v1 cartridge
#endif
#include "game.h"
#define ST_ACH_MASK_BYTES 16u
#define ST_ACH_COUNT 64u
enum {
#define ST_ACH(id,symbol,title,requirement,active,hidden,story) ST_ACH_##symbol=id,
#include "achievement_catalog.def"
#undef ST_ACH
};
typedef struct { const char *title,*requirement; uint8_t active,hidden,story; } STAchievementInfo;
extern const STAchievementInfo st_ach_catalog[ST_ACH_COUNT];
typedef struct {
    uint8_t profile[ST_ACH_MASK_BYTES],career[ST_ACH_MASK_BYTES],new_this_career[ST_ACH_MASK_BYTES];
    int64_t net_port_margin;
} STAchievementState;
typedef struct {
    char name[ST_SCORE_MAX_NAME+1u];
    uint8_t facts[ST_ACH_MASK_BYTES],new_facts[ST_ACH_MASK_BYTES],ending;
} STAchievementStory;
uint8_t st_ach_has(const uint8_t *mask,unsigned id);
/* Caller must supply a verified gameplay event. Pending IDs cannot be awarded.
 * Returns one only on the first lifetime award. */
uint8_t st_ach_record(STAchievementState *state,unsigned id);
void st_ach_begin(STAchievementState *state);
void st_ach_sale(STAchievementState *state,const STGame *before,const STGame *after,uint8_t good);
void st_ach_quest(STAchievementState *state,uint8_t accepted_event);
void st_ach_encounter(STAchievementState *state,const STGame *before,const STGame *after,uint8_t outcome);
void st_ach_observe(STAchievementState *state,const STGame *g);
void st_ach_story(const STAchievementState *state,const STGame *g,STAchievementStory *out);
const char *st_ach_title(const uint8_t *profile,unsigned id);
const char *st_ach_requirement(const uint8_t *profile,unsigned id);
#endif
