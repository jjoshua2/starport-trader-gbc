/* Host fixture compatibility helpers. GPL-2.0-or-later */
#ifndef ST_ACHIEVEMENT_LAB_H
#define ST_ACHIEVEMENT_LAB_H
#include "achievement_state.h"
void st_ach_sale(STAchievementState *s,const STGame *before,const STGame *after,uint8_t good);
void st_ach_cargo_transition(STAchievementState *s,const STGame *before,const STGame *after,uint8_t departed,uint8_t sold_good);
void st_ach_encounter(STAchievementState *s,const STGame *before,uint8_t outcome,const STEncounterEvidence *evidence);
#endif
