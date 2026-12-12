/* Career results and rankings for Starport Trader.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef __SDCC
#pragma bank 4
#endif
#include "lifetime.h"
#include "career.h"
#include "campaign.h"
#include <string.h>

uint8_t st_career_name_valid(const char *name) ST_SCORE_BANKED {
    uint8_t i;
    if(!name || !name[0] || name[0]==' ')return 0u;
    for(i=0u;i<=ST_SCORE_MAX_NAME;i++){
        unsigned char ch=(unsigned char)name[i];
        if(!ch)return (uint8_t)(i && name[i-1u]!=' ');
        if(ch<32u || ch>126u)return 0u;
    }
    return 0u;
}
uint8_t st_career_copy_name(char *dest,const char *src) ST_SCORE_BANKED {
    uint8_t first=0u,end=0u,i;
    if(!dest || !src)return 0u;
    while(end<ST_SCORE_MAX_NAME && src[end]){
        unsigned char ch=(unsigned char)src[end];
        if(ch<32u || ch>126u)return 0u;
        end++;
    }
    if(end==ST_SCORE_MAX_NAME && src[end])return 0u;
    while(first<end && src[first]==' ')first++;
    while(end>first && src[end-1u]==' ')end--;
    if(first==end)return 0u;
    for(i=0u;i<end-first;i++)dest[i]=src[first+i];
    for(;i<=ST_SCORE_MAX_NAME;i++)dest[i]=0;
    return 1u;
}
static uint8_t score_ending(uint8_t ending){
    if(ending==ST_CAREER_CHARTERED)return ST_SCORE_MOON;
    if(ending==ST_CAREER_RETIRED)return ST_SCORE_RETIRED;
    return ST_SCORE_KILLED;
}
int32_t st_career_worth(const STGame *g) ST_SCORE_BANKED {
    return st_score_current_worth(st_game_ship_tradein(g),g->credits,g->debt,
                                  g->campaign.moon_bought || g->game_over==ST_CAREER_CHARTERED);
}
int32_t st_career_points_for_worth(const STGame *g,int32_t worth) ST_SCORE_BANKED {
    return st_score_points(score_ending(g->game_over),g->days,worth,g->difficulty);
}
int32_t st_career_points(const STGame *g) ST_SCORE_BANKED {
    return st_career_points_for_worth(g,st_career_worth(g));
}
int32_t st_career_entry_points(const STHighScore *entry) ST_SCORE_BANKED {
    return st_score_points(entry->ending,entry->days,entry->worth,entry->difficulty);
}
uint8_t st_career_finish(STGame *g,STHighScores *scores,uint8_t ending) ST_SCORE_BANKED {
    STHighScore result;
    if(!g || !scores || g->encounter.active)return 0;
    if(ending==ST_CAREER_RETIRED){
        if(g->game_over || !g->hull)return 0;
    }else if(ending==ST_CAREER_DEFEAT){
        if(g->game_over!=ST_CAREER_PENDING_DEFEAT)return 0;
    }else if(ending==ST_CAREER_CHARTERED){
        if(!g->hull || st_campaign_event(g)!=ST_EVENT_MOON_CLAIM)return 0;
    }else return 0;

    g->game_over=ending;
    memset(&result,0,sizeof(result));
    strcpy(result.name,st_career_name_valid(g->commander_name) ? g->commander_name : "COMMANDER");
    result.ending=score_ending(ending);
    result.difficulty=g->difficulty;
    result.days=g->days;
    result.worth=st_career_worth(g);
    /* Personal best uses the player's own board before insertion. A
     * score tie stays a tie even when worth changes the ranking order. */
    if(!scores->entries[0].name[0])g->career_extension[ST_RESULT_RECORD]=ST_RECORD_FIRST;
    else{
        int32_t previous=st_career_entry_points(&scores->entries[0]);
        int32_t points=st_career_entry_points(&result);
        g->career_extension[ST_RESULT_RECORD]=points>previous?ST_RECORD_BEST:
            points==previous?ST_RECORD_TIE:ST_RECORD_NONE;
    }
    (void)st_scores_insert(scores,&result);
    return 1;
}
