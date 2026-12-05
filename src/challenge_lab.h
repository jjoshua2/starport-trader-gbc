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
#define ST_LAB_WARZONE 1u
#define ST_LAB_TRADE_WAR 2u
#define ST_LAB_POLICE_STATE 4u
#define ST_LAB_FRONTIER 8u
#define ST_LAB_SCARCE 16u
#define ST_LAB_HIGH_STAKES 32u
#define ST_LAB_MODIFIERS 63u /* historical diagnostic knobs */
#define ST_SCENARIO_WARZONE 1u
#define ST_SCENARIO_EMBARGO 2u
#define ST_SCENARIO_POLICE 4u
#define ST_SCENARIO_NETWORK 8u
#define ST_SCENARIO_CORE 7u
#define ST_SCENARIO_ALL 15u
enum { ST_LAB_CLASSIC, ST_LAB_CUSTOM, ST_LAB_HARD_PLUS, ST_LAB_IMPOSSIBLE_PLUS, ST_LAB_DIAGNOSTIC };
typedef struct {
    const char *name;
    uint8_t base_difficulty,exact_ship_weights,ship_trials,gear_trials,fill_percent,crew_bonus;
    uint8_t mask,mode,scenario;
} STLabProfile;
extern const STLabProfile *st_lab_profile;
extern uint8_t st_lab_skill_budget;
int st_lab_select(const char *name);
int st_lab_custom(uint8_t difficulty,uint8_t mask);
void st_lab_begin(uint32_t seed);
uint8_t st_lab_scenario(void);
uint8_t st_lab_scenario_select(uint8_t difficulty,uint8_t scenario,uint8_t mode);
uint8_t st_lab_export_allowed(uint8_t x,uint8_t good);
uint8_t st_lab_police(uint8_t base);
uint8_t st_lab_reverse_wormholes(void);
const char *st_lab_requested_name(void);
uint8_t st_lab_mask(void);
uint8_t st_lab_mode(void);
uint8_t st_lab_cost(uint8_t base);
uint16_t st_lab_patrol_range(uint16_t base);
uint8_t st_lab_pirates(uint8_t base);
uint16_t st_lab_recovery_fee(void);
uint8_t st_lab_applies(const STOpponentParams *p);
uint8_t st_lab_ship_roll(uint8_t die);
#endif
