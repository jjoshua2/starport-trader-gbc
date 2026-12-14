/* First original Space Trader 1.2.2 port events. GPL-2.0-or-later.
 * Original rules: Pieter Spronck (C) 2000-2005.
 */
#ifndef ST_CAMPAIGN_H
#define ST_CAMPAIGN_H
#include "game.h"
/* Exclusion sets for the three ordered timed-quest initialization stages. */
#define ST_QUEST_SCAN_CAMPAIGN 0u
#define ST_QUEST_SCAN_CARGO 1u
#define ST_QUEST_SCAN_EXPERIMENT 2u
uint8_t st_quest_nearest_unused(const STGame *g,uint8_t destination,uint8_t stage) ST_GAME_BANKED;
#define ST_EVENT_NONE 0u
#define ST_EVENT_MOON_SALE 1u
#define ST_EVENT_MOON_CLAIM 2u
#define ST_EVENT_SKILL 3u
#define ST_EVENT_ERASE_RECORD 4u
#define ST_EVENT_CARGO 5u
#define ST_EVENT_MEDICINE_PICKUP 6u
#define ST_EVENT_MEDICINE_DELIVERY 7u
#define ST_EVENT_ARTIFACT_PICKUP 8u
#define ST_EVENT_ARTIFACT_DELIVERY 9u
#define ST_EVENT_JAREK_PICKUP 10u
#define ST_EVENT_JAREK_DELIVERY 11u
#define ST_EVENT_INVASION_WARNING 12u
#define ST_EVENT_INVASION_RESCUED 13u
#define ST_EVENT_INVASION_FAILED 14u
#define ST_EVENT_COMPACTOR 15u
#define ST_INVASION_FAILED 8u
#define ST_INVASION_REWARD 9u
#define ST_INVASION_COMPLETE 10u
#define ST_INVASION_ACKNOWLEDGED 11u
#define ST_EVENT_DEVIDIA 22u
#define ST_EVENT_GEMULON 32u
#define ST_EVENT_WILD_PICKUP 16u
#define ST_EVENT_WILD_DELIVERY 17u
#define ST_EVENT_WILD_LEAVE 18u
#define ST_EVENT_REACTOR_PICKUP 19u
#define ST_EVENT_REACTOR_DELIVER 20u
#define ST_EVENT_MORGAN_LASER 21u
#define ST_EVENT_TRIBBLE_BUY 22u
#define ST_EVENT_TRIBBLE_SELL 23u
#define ST_EVENT_LOTTERY 24u
#define ST_EVENT_MONSTER_OFFER 25u
#define ST_EVENT_MONSTER_REWARD 26u
#define ST_EVENT_DRAGONFLY_OFFER 27u
#define ST_EVENT_DRAGONFLY_CLUE 28u
#define ST_EVENT_DRAGONFLY_REWARD 29u
#define ST_EVENT_LIGHTNING_SHIELD 30u
#define ST_EVENT_SCARAB_OFFER 31u
#define ST_EVENT_SCARAB_DESTROYED 32u
#define ST_EVENT_HULL_UPGRADE 33u
#define ST_EVENT_EXPERIMENT_OFFER 34u
#define ST_EVENT_EXPERIMENT_STOP 35u
#define ST_EVENT_EXPERIMENT_FAILED 36u
#define ST_EVENT_LOTTERY_REWARD 1000UL
#define ST_EVENT_KRAVAT 50u
#define ST_EVENT_NO_LOCATION 255u
#define ST_EVENT_JAPORI 41u
#define ST_EVENT_UTOPIA 109u
#define ST_EVENT_MOON_PRICE 500000UL
#define ST_EVENT_SKILL_PRICE 3000UL
#define ST_EVENT_RECORD_PRICE 5000UL
#define ST_EVENT_CARGO_PRICE 1000UL
#define ST_EVENT_ARTIFACT_REWARD 20000UL
#define ST_EVENT_MEDICINE_BAYS 10u

void st_campaign_init(STGame *g) ST_GAME_BANKED;
void st_campaign_lottery_init(STGame *g) ST_GAME_BANKED;
void st_campaign_expand(STGame *g) ST_GAME_BANKED;
void st_campaign_advance(STGame *g) ST_GAME_BANKED;
void st_campaign_wild_init(STGame *g) ST_GAME_BANKED;
uint8_t st_campaign_wild_valid(const STGame *g) ST_GAME_BANKED;
uint8_t st_campaign_wild_armed(const STGame *g) ST_GAME_BANKED;
/* Include any pending inspection fine in the total charge. */
typedef struct { uint32_t fine; uint16_t days; } STArrestQuote;
void st_campaign_arrest_quote(const STGame *g,uint16_t inspection,STArrestQuote *quote) ST_GAME_BANKED;
void st_campaign_wild_arrest(STGame *g) ST_GAME_BANKED;
uint8_t st_campaign_valid(const STGame *g) ST_GAME_BANKED;
uint8_t st_campaign_event(const STGame *g) ST_GAME_BANKED;
uint8_t st_campaign_open_quests(const STGame *g) ST_GAME_BANKED;
/* Read-only resource prerequisites for the disclosed offer. The accept
 * paths share these checks; this does not discover or consume an event. */
uint8_t st_campaign_accept_status(const STGame *g,uint8_t event) ST_GAME_BANKED;
uint8_t st_campaign_accept(STGame *g) ST_GAME_BANKED;
void st_campaign_lost_cargo(STGame *g) ST_GAME_BANKED;
#endif
