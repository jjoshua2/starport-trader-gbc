/* Profile-local newspaper and survey assignment; no extra save bytes. */
#ifndef ST_ACHIEVEMENT_LEGACY_H
#define ST_ACHIEVEMENT_LEGACY_H
#include "save_codec.h"
#define ST_LEGACY_REWARD 600u
/* Classic can earn the story badges without a profile-funded score advantage. */
static inline uint8_t st_legacy_paid(const STAchievementState *s){
    return s->mode || s->starting_budget>20u;
}
uint8_t st_legacy_offer(STAchievementState *s,const STGame *g,const volatile uint8_t *ram) ST_ACH_BANKED;
uint8_t st_legacy_read(STAchievementState *s,const STGame *g) ST_ACH_BANKED;
uint8_t st_legacy_accept(STAchievementState *s,const STGame *g) ST_ACH_BANKED;
uint8_t st_legacy_advance(STAchievementState *s,STGame *g) ST_ACH_BANKED;
#ifndef __SDCC
uint8_t st_legacy_headline(const STAchievementState *s,char out[96]);
#endif
#endif
