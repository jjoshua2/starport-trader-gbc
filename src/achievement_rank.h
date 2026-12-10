/* CRC-owned separate NG+ ranking records. GPL-2.0-or-later */
#ifndef ST_ACHIEVEMENT_RANK_H
#define ST_ACHIEVEMENT_RANK_H
#include "save_codec.h"
#ifdef ST_ACHIEVEMENT_SAVE_LAB
uint8_t st_ng_read_scores(STNGScores *out,const volatile uint8_t *ram,uint8_t index) ST_SAVE_BANKED;
void st_ng_write_scores(volatile uint8_t *ram,uint8_t next,uint8_t previous,const STGame *g,
    const STAchievementState *achievement,uint8_t prior_ending) ST_SAVE_BANKED;
#endif
#endif
