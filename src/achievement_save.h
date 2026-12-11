#ifndef ST_ACHIEVEMENT_SAVE_H
#define ST_ACHIEVEMENT_SAVE_H
#include "save_codec.h"
#ifdef ST_ACHIEVEMENT_SAVE_LAB
/* Private codec helpers; callers supply the validated selected copy. */
uint8_t st_save_read_legacy_entry_at(STLegacyEntry *entry,const volatile uint8_t *ram,uint8_t position,uint8_t index) ST_SAVE_BANKED;
uint8_t st_ach_save_choose_story(STAchievementStory *out,const volatile uint8_t *ram,const char *name,uint8_t *fact,uint8_t index,uint8_t count) ST_SAVE_BANKED;
uint8_t st_ach_save_read_story(STAchievementStory *out,const volatile uint8_t *ram,uint8_t position,uint8_t index) ST_SAVE_BANKED;
void st_ach_save_write(volatile uint8_t *ram,uint8_t next,uint8_t previous,const STGame *g,
                       const STAchievementState *achievement,uint8_t prior_ending) ST_SAVE_BANKED;
#endif
#endif
