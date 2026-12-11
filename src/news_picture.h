/* Stable native illustration identity, shared with host coverage.
 * Distinct original templates get separate cover and interior images.
 * GPL-2.0-or-later. */
#ifndef ST_NEWS_PICTURE_H
#define ST_NEWS_PICTURE_H
#include "news.h"
#define ST_NEWS_PICTURE_COUNT 158u
static inline uint8_t st_news_picture_id(uint8_t kind,uint8_t prefix,uint8_t politics,uint8_t local){
    if(kind>=1u && kind<=7u)
        return local?kind-1u:(uint8_t)(7u+6u*(kind-1u)+(prefix<6u?prefix:0u));
    switch(kind){
        case ST_NEWS_MOON:return 49u;
        case ST_NEWS_VILLAIN:if(prefix<4u)return 50u+prefix;break;
        case ST_NEWS_HERO:if(prefix<3u)return 54u+prefix;break;
        case ST_NEWS_QUIET:return 57u;
        case ST_NEWS_TRIBBLE_BUYER:return 58u;
        case ST_NEWS_MONSTER:return 59u;
        case ST_NEWS_DRAGONFLY:if(prefix<5u)return 60u+prefix;break;
        case ST_NEWS_BOSS_WIN:if(prefix<2u)return 65u+prefix;break;
        case ST_NEWS_SCARAB:if(prefix<3u)return 67u+prefix;break;
        case ST_NEWS_EXPERIMENT:if(prefix<4u)return 70u+prefix;break;
        case ST_NEWS_CAPTAIN:if(prefix<6u)return 74u+prefix;break;
        case ST_NEWS_EVENT:if(prefix<10u)return 80u+prefix;break;
        case ST_NEWS_CANNED:if(politics<17u && prefix<4u)return 90u+politics*4u+prefix;break;
    }
    return 57u;
}
#endif
