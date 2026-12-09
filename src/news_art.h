/* Original printed newspaper cuts and paper-turn effect. GPL-2.0-or-later. */
#ifndef ST_NEWS_ART_H
#define ST_NEWS_ART_H
#include "news.h"
void st_news_art(const STGame *g,const STNewsStory *story,uint8_t cover,uint8_t row) ST_GAME_BANKED;
void st_news_turn(void) ST_GAME_BANKED;
#endif
