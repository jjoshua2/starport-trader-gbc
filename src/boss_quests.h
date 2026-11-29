/* Space Trader 1.2.2 original combat quests. GPL-2.0-or-later. */
#ifndef ST_BOSS_QUESTS_H
#define ST_BOSS_QUESTS_H
#include "game.h"
#define ST_BOSS_ACAMAR 0u
#define ST_BOSS_BARATAS 6u
#define ST_BOSS_MELINA 59u
#define ST_BOSS_REGULAS 82u
#define ST_BOSS_ZALKON 118u
#define ST_MONSTER_REWARD 15000UL
#define ST_MONSTER_MAX_HULL 500u
#define ST_BOSS_ACTIVE 1u
#define ST_MONSTER_KILLED 2u
#define ST_MONSTER_COMPLETE 3u
#define ST_DRAGONFLY_KILLED 5u
#define ST_DRAGONFLY_REWARD 6u
#define ST_DRAGONFLY_COMPLETE 7u
void st_boss_init(STGame *g) ST_GAME_BANKED;
uint8_t st_boss_valid(const STGame *g) ST_GAME_BANKED;
uint8_t st_boss_event(const STGame *g) ST_GAME_BANKED;
uint8_t st_boss_accept(STGame *g,uint8_t event) ST_GAME_BANKED;
uint8_t st_boss_open(const STGame *g) ST_GAME_BANKED;
uint8_t st_boss_reserved(const STGame *g,uint8_t world) ST_GAME_BANKED;
uint16_t st_monster_hull(const STGame *g) ST_GAME_BANKED;
void st_boss_advance(STGame *g) ST_GAME_BANKED;
uint8_t st_boss_contact(STGame *g,const STEncounterShip *player) ST_GAME_BANKED;
void st_boss_resolve(STGame *g,uint8_t kind,uint8_t phase) ST_GAME_BANKED;
#endif
