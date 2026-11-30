/* Host-only experiment configuration; NEVER enabled in a cartridge build.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef ST_CHALLENGE_LAB_H
#define ST_CHALLENGE_LAB_H
#if !defined(ST_CHALLENGE_LAB) || defined(__SDCC)
#error Challenge lab is restricted to its separate native test binary
#endif
#include "opponent.h"
#define ST_LAB_ANY_DIFFICULTY 255u
typedef struct {
    const char *name;
    uint8_t base_difficulty,exact_ship_weights,ship_trials,gear_trials,fill_percent,crew_bonus;
} STLabProfile;
extern const STLabProfile *st_lab_profile;
extern uint8_t st_lab_skill_budget;
int st_lab_select(const char *name);
uint8_t st_lab_applies(const STOpponentParams *p);
uint8_t st_lab_ship_roll(uint8_t die);
#endif
