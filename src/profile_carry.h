/* Player data that follows a replacement captain. GPL-2.0-or-later */
#ifndef ST_PROFILE_CARRY_H
#define ST_PROFILE_CARRY_H
#include "lifetime.h"
typedef struct {
    uint16_t preferences;
    uint8_t leave_empty,combat_options,service_tips,lifetime[ST_LIFETIME_BYTES];
#ifdef ST_ACHIEVEMENT_REVIEW
    STFrontierRecord frontier;
#endif
} STProfileCarry;
void st_profile_capture(STProfileCarry *profile) ST_GAME_BANKED;
void st_profile_apply(const STProfileCarry *profile) ST_GAME_BANKED;
#endif
