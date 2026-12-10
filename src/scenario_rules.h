/* Career-local NG+ rules, based on the calibrated scenario lab.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_SCENARIO_RULES_H
#define ST_SCENARIO_RULES_H
#include "galaxy.h"
#define ST_RULE_CLASSIC 0u
#define ST_RULE_WARZONE 1u
#define ST_RULE_EMBARGO 2u
#define ST_RULE_POLICE 4u
#define ST_RULE_NETWORK 8u
#define ST_RULE_IMPOSSIBLE_PLUS 16u
static inline uint8_t st_scenario_valid(uint8_t rule){
    return rule==0u || rule==1u || rule==2u || rule==4u || rule==8u || rule==16u;
}
static inline uint8_t st_scenario_export(uint8_t rule,uint8_t x,uint8_t good){
    if(rule!=ST_RULE_EMBARGO && rule!=ST_RULE_IMPOSSIBLE_PLUS)return 1u;
    return !((x<ST_GALAXY_WIDTH/2u && good==ST_GOOD_ROBOTS) ||
             (x>=ST_GALAXY_WIDTH/2u && good==ST_GOOD_MACHINES));
}
static inline uint8_t st_scenario_pirates(uint8_t rule,uint8_t base){
    if(rule==ST_RULE_POLICE)return base/2u;
    if(rule==ST_RULE_WARZONE || rule==ST_RULE_IMPOSSIBLE_PLUS)return base>=4u?base+1u:base;
    return base;
}
static inline uint8_t st_scenario_police(uint8_t rule,uint8_t base){
    return rule==ST_RULE_POLICE && base && base<7u?(base>=5u?7u:base+2u):base;
}
static inline uint8_t st_scenario_engine_rule(uint8_t mode,uint8_t scenario){
    return mode==3u?ST_RULE_IMPOSSIBLE_PLUS:scenario;
}
#endif
