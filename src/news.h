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
typedef struct {
    uint8_t world,kind,prefix;
} STNewsStory;
/* Read one headline by index without advancing the galaxy's RNG. */
uint8_t st_news_story(const STGame *g,uint8_t index,STNewsStory *out) ST_GAME_BANKED;
uint8_t st_news_buy(STGame *g) ST_GAME_BANKED;
#endif
