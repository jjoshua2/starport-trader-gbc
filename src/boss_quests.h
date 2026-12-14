/* Original Space Trader 1.2.2 named campaign encounters. GPL-2.0-or-later. */
#ifndef ST_BOSS_QUESTS_H
#define ST_BOSS_QUESTS_H
#include "game.h"
#define ST_BOSS_ACAMAR 0u
#define ST_BOSS_BARATAS 6u
#define ST_BOSS_MELINA 59u
#define ST_BOSS_REGULAS 82u
#define ST_BOSS_ZALKON 118u
#define ST_BOSS_MONSTER_SHIP 10u
#define ST_BOSS_DRAGONFLY_SHIP 11u
#define ST_BOSS_SCARAB_SHIP 13u
#define ST_SCARAB_HUNT 1u
#define ST_SCARAB_KILLED 2u
#define ST_SCARAB_REWARD 3u
#define ST_SCARAB_UPGRADED 4u
#define ST_SCARAB_SPENT 5u
#define ST_SCARAB_HULL_BONUS 50u
void st_scarab_init(STGame *g) ST_GAME_BANKED;
uint8_t st_scarab_valid(const STGame *g) ST_GAME_BANKED;
void st_scarab_ship_replaced(STGame *g) ST_GAME_BANKED;
void st_boss_init(STGame *g) ST_GAME_BANKED;
uint8_t st_boss_valid(const STGame *g) ST_GAME_BANKED;
uint8_t st_boss_event(const STGame *g) ST_GAME_BANKED;
/* First free slot usable by the Lightning reward, or ST_SLOTS. */
uint8_t st_lightning_shield_slot(const STGame *g) ST_GAME_BANKED;
uint8_t st_boss_accept(STGame *g,uint8_t event) ST_GAME_BANKED;
uint8_t st_boss_open_quests(const STGame *g) ST_GAME_BANKED;
uint8_t st_boss_dragonfly_target(uint8_t status) ST_GAME_BANKED;
uint16_t st_boss_monster_hull(const STGame *g) ST_GAME_BANKED;
void st_boss_set_monster_hull(STGame *g,uint16_t hull) ST_GAME_BANKED;
void st_boss_advance(STGame *g) ST_GAME_BANKED;
uint8_t st_boss_due(const STGame *g) ST_GAME_BANKED;
void st_boss_start(STGame *g,const STEncounterShip *player,uint8_t kind) ST_GAME_BANKED;
void st_boss_won(STGame *g,uint8_t kind) ST_GAME_BANKED;
#endif
