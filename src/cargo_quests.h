/* Space Trader 1.2.2 special cargo mechanics, GPL-2.0-or-later. */
#ifndef ST_CARGO_QUESTS_H
#define ST_CARGO_QUESTS_H
#include "game.h"
#define ST_REACTOR_NIX 67u
#define ST_REACTOR_OFFER 0u
#define ST_TRIBBLE_OFFER 1u
#define ST_TRIBBLE_FIRST_BUYER 2u
#define ST_TRIBBLE_MAX 100000UL
#define ST_TRIBBLE_PRICE 1000UL
#define ST_REACTOR_MELTDOWN 20u
#define ST_REACTOR_REWARD 21u
#define ST_REACTOR_COMPLETE 22u
#define ST_CARGO_NOTICE_NONE 0u
#define ST_CARGO_NOTICE_REACTOR 1u
#define ST_CARGO_NOTICE_DANGER 2u
#define ST_CARGO_NOTICE_FOOD 3u
#define ST_CARGO_NOTICE_CRYSTALS 4u
#define ST_CARGO_NOTICE_RADIATION 5u
#define ST_CARGO_NOTICE_MELTDOWN 6u
#define ST_CARGO_NOTICE_OG 7u
void st_cargo_quests_init(STGame *g) ST_GAME_BANKED;
uint8_t st_cargo_quests_valid(const STGame *g) ST_GAME_BANKED;
uint8_t st_cargo_quest_event(const STGame *g) ST_GAME_BANKED;
/* First free slot usable by Morgan's reward, or ST_SLOTS when none fits. */
uint8_t st_morgan_laser_slot(const STGame *g) ST_GAME_BANKED;
uint8_t st_cargo_quest_accept_status(const STGame *g,uint8_t event) ST_GAME_BANKED;
uint8_t st_cargo_quest_accept(STGame *g,uint8_t event) ST_GAME_BANKED;
static inline uint8_t st_reactor_warp_warning(const STGame *g,uint8_t jump){
    return !jump && g->cargo_quests.reactor==ST_REACTOR_MELTDOWN-1u;
}
uint8_t st_reactor_active(const STGame *g) ST_GAME_BANKED;
uint8_t st_reactor_bays(const STGame *g) ST_GAME_BANKED;
uint32_t st_tribbles(const STGame *g) ST_GAME_BANKED;
void st_tribbles_set(STGame *g,uint32_t count) ST_GAME_BANKED;
uint8_t st_tribble_buyer_at(const STGame *g,uint8_t world) ST_GAME_BANKED;
void st_cargo_quests_depart(STGame *g) ST_GAME_BANKED;
void st_cargo_quests_depart_elapsed(STGame *g,uint8_t elapsed) ST_GAME_BANKED;
void st_cargo_quests_arrive(STGame *g) ST_GAME_BANKED;
void st_cargo_quests_lost(STGame *g) ST_GAME_BANKED;
#endif
