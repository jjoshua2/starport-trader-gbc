/* Source-derived Space Trader newspaper. GPL-2.0-or-later. */
#ifndef ST_NEWS_H
#define ST_NEWS_H
#include "game.h"
#define ST_NEWS_MOON 8u
#define ST_NEWS_VILLAIN 9u
#define ST_NEWS_HERO 10u
#define ST_NEWS_QUIET 11u
#define ST_NEWS_TRIBBLE_BUYER 12u
#define ST_NEWS_MONSTER 13u
#define ST_NEWS_DRAGONFLY 14u
#define ST_NEWS_BOSS_WIN 15u
#define ST_NEWS_SCARAB 16u
#define ST_NEWS_EXPERIMENT 17u
#define ST_NEWS_CAPTAIN 18u
#define ST_NEWS_EVENT 19u
#define ST_NEWS_CANNED 20u
/* Distinct original special stories for the current port visit. */
#define ST_PORT_WILD_ARREST 0u
#define ST_PORT_MEDICINE_DELIVERY 1u
#define ST_PORT_JAPORI 2u
#define ST_PORT_ARTIFACT 3u
#define ST_PORT_JAREK 4u
#define ST_PORT_WILD 5u
#define ST_PORT_GEMULON_RESCUED 6u
#define ST_PORT_GEMULON_FAILED 7u
#define ST_PORT_INVASION 8u
#define ST_PORT_LITTER 9u
#define ST_PORT_DRAGONFLY_OFFER 10u
#define ST_PORT_DRAGONFLY_CLUE_1 11u
#define ST_PORT_DRAGONFLY_CLUE_2 12u
#define ST_PORT_DRAGONFLY_CLUE_3 13u
#define ST_PORT_MONSTER_REWARD 14u
#define ST_PORT_DRAGONFLY_REWARD 15u
#define ST_PORT_SCARAB_OFFER 16u
#define ST_PORT_SCARAB_DESTROYED 17u
#define ST_PORT_EXPERIMENT_STOP 18u
#define ST_PORT_EXPERIMENT_FAILED 19u
#define ST_PORT_NEWS_COUNT 20u
#define ST_PORT_NEWS_BIT(event) (1UL<<(event))
#define ST_PORT_NEWS_MASK ((1UL<<ST_PORT_NEWS_COUNT)-1UL)
void st_news_note_local(STGame *g,uint8_t event) ST_GAME_BANKED;
typedef struct {
    uint8_t world,kind,prefix;
} STNewsStory;
/* Original local, captain and personalized headlines fit within 96 bytes. */
#define ST_NEWS_DETAIL_BYTES 96u
uint8_t st_news_detail_text(const STGame *g,const STNewsStory *story,char text[ST_NEWS_DETAIL_BYTES]) ST_GAME_BANKED;
/* Read one headline by index without advancing the galaxy's RNG. */
uint8_t st_news_story(const STGame *g,uint8_t index,STNewsStory *out) ST_GAME_BANKED;
/* Read the current story and, when present, its immediate successor in
 * one deterministic traversal. Return the initialized entry count. */
uint8_t st_news_story_pair(const STGame *g,uint8_t index,STNewsStory out[2]) ST_GAME_BANKED;
/* Check the existing paid edition and spendable balance without buying. */
uint8_t st_news_buy_status(const STGame *g) ST_GAME_BANKED;
uint8_t st_news_buy(STGame *g) ST_GAME_BANKED;
#endif
