/* Original printed newspaper cuts and paper-turn effect. GPL-2.0-or-later. */
#ifndef ST_NEWS_ART_H
#define ST_NEWS_ART_H
#include "news.h"
void st_news_art(const STGame *g,const STNewsStory *story,uint8_t cover,uint8_t row) ST_GAME_BANKED;
void st_news_turn(void) ST_GAME_BANKED;
#ifndef ST_NEWS_FULL_ART
/* Compact 32/64-bank picture table lives with its banked uploader. */
void st_news_compact_upload(uint8_t kind) ST_GAME_BANKED;
#endif
/* Keep newspaper navigation in its own bank. Main retains ownership of
 * the active page and the autosave timer; BOUGHT marks dirty before the
 * animation, TURN animates without touching persistent state. */
enum { ST_NEWS_INPUT_STAY, ST_NEWS_INPUT_TURN, ST_NEWS_INPUT_BOUGHT, ST_NEWS_INPUT_EXIT, ST_NEWS_INPUT_REFUSED };
uint8_t st_news_input(STGame *g,uint8_t key,uint8_t *index,uint8_t *feedback) ST_GAME_BANKED;
#endif
