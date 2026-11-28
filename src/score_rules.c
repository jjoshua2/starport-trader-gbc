/* Original GetScore + EndOfGame table ranking adapted from
 * Space Trader 1.2.2 Src/Traveler.c and Src/Money.c.
 * (C) 2000-2005 Pieter Spronck, GPL-2.0-or-later.
 * Deliberately preserves original high-score tie order:
 * later day count ranks above earlier days if points + worth match.
 */
#ifdef __SDCC
#pragma bank 4
#endif
#include "score_rules.h"
#include <string.h>

int32_t st_score_current_worth(int32_t ship,uint32_t credits,uint32_t debt,
                               uint8_t moon_bought) ST_SCORE_BANKED {
    /* Values are bounded by the original 8-digit credit cap in a valid game. */
    return ship+(int32_t)credits-(int32_t)debt+
           (moon_bought?ST_SCORE_MOON_COST:0L);
}
int32_t st_score_points(uint8_t ending,uint16_t days,int32_t worth,
                        uint8_t difficulty) ST_SCORE_BANKED {
    int32_t timing;
    if(difficulty>=5u || ending>ST_SCORE_MOON)return -1;
    if(worth>=1000000L)worth=1000000L+(worth-1000000L)/10L;
    if(ending!=ST_SCORE_MOON){
        int32_t factor=ending==ST_SCORE_RETIRED?95L:90L;
        /* Divide the whole part before scaling to avoid 32-bit overflow. */
        int32_t points=(worth/50000L)*factor+((worth%50000L)*factor)/50000L;
        return ((int32_t)difficulty+1L)*points;
    }
    timing=((int32_t)difficulty+1L)*100L-(int32_t)days;
    if(timing<0L)timing=0L;
    return ((int32_t)difficulty+1L)*((worth+timing*1000L)/500L);
}
void st_scores_clear(STHighScores *scores) ST_SCORE_BANKED {
    if(scores)memset(scores,0,sizeof(*scores));
}
int8_t st_scores_insert(STHighScores *scores,const STHighScore *entry) ST_SCORE_BANKED {
    uint8_t i,j;
    int32_t value;
    if(!scores || !entry || !entry->name[0] ||
       entry->ending>ST_SCORE_MOON || entry->difficulty>=5u)return -1;
    value=st_score_points(entry->ending,entry->days,entry->worth,entry->difficulty);
    for(i=0;i<ST_SCORE_HIGHSCORES;i++){
        const STHighScore *old=&scores->entries[i];
        int32_t old_value=st_score_points(old->ending,old->days,old->worth,old->difficulty);
        if(value>old_value ||
          (value==old_value && entry->worth>old->worth) ||
          (value==old_value && entry->worth==old->worth && entry->days>old->days) ||
          !old->name[0]){
            for(j=ST_SCORE_HIGHSCORES-1u;j>i;--j)
                scores->entries[j]=scores->entries[j-1u];
            scores->entries[i]=*entry;
            scores->entries[i].name[ST_SCORE_MAX_NAME]='\0';
            return (int8_t)i;
        }
    }
    return -1;
}
