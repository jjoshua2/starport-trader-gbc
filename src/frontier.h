/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_FRONTIER_H
#define ST_FRONTIER_H
#include "game.h"
enum { F_OK, F_LOCKED, F_ROUTE, F_SPACE, F_FUNDS, F_NEED, F_CLOSED, F_WEAPON,
       F_BLOCKED, F_SOLD, F_SLOT, F_BUSY, F_SEIZED, F_TIME, F_WITHDRAW, F_DAMAGE };
enum { F_INVESTIGATE, F_PUBLISH, F_RESERVE, F_COMMIT, F_SITE, F_ALT, F_SPECIAL,
       F_TREATY, F_FIGHT, F_RETREAT, F_DECIDE, F_GRANT, F_ABORT };
enum { F_SUPPLY=1, F_SURVEY_JOB };
typedef struct { uint8_t x,y,tech,edges,export_good; } STFrontierPort;
void st_front_info(uint8_t port,STFrontierPort *out) ST_GAME_BANKED;
uint8_t st_front_allowed(const STFrontierRecord *p,uint8_t charter) ST_GAME_BANKED;
uint8_t st_front_begin(STGame *g,uint8_t charter,uint16_t wins) ST_GAME_BANKED;
uint8_t st_front_valid(const STGame *g,uint16_t wins) ST_GAME_BANKED;
uint8_t st_front_route(const STGame *g,uint8_t to) ST_GAME_BANKED;
uint8_t st_front_seizure(const STGame *g,uint8_t to) ST_GAME_BANKED;
uint8_t st_front_fly(STGame *g,uint8_t to) ST_GAME_BANKED;
void st_front_clock(STGame *g) ST_GAME_BANKED;
uint8_t st_front_act(STGame *g,uint8_t act) ST_GAME_BANKED;
uint8_t st_front_job(STGame *g,uint8_t job) ST_GAME_BANKED;
uint8_t st_front_embargo(const STFrontier *f,uint8_t port) ST_GAME_BANKED;
uint16_t st_front_quote(const STGame *g,uint8_t good,uint8_t sell) ST_GAME_BANKED;
uint8_t st_front_limit(const STGame *g,uint8_t good,uint8_t sell,uint8_t *limit) ST_GAME_BANKED;
uint8_t st_front_order(STGame *g,uint8_t good,uint8_t sell,uint8_t units) ST_GAME_BANKED;
uint8_t st_front_trade(STGame *g,uint8_t good,uint8_t sell) ST_GAME_BANKED;
uint8_t st_front_fit(STGame *g,uint8_t item,uint8_t buy) ST_GAME_BANKED;
uint8_t st_front_license(const STFrontierRecord *r,uint8_t item) ST_GAME_BANKED;
#endif
