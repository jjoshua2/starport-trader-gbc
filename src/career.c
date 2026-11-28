/* Career results and rankings for Starport Trader.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef __SDCC
#pragma bank 4
#endif
#include "career.h"
#include <string.h>

static uint8_t score_ending(uint8_t ending){
    if(ending==ST_CAREER_CHARTERED)return ST_SCORE_MOON;
    if(ending==ST_CAREER_RETIRED)return ST_SCORE_RETIRED;
    return ST_SCORE_KILLED;
}
int32_t st_career_worth(const STGame *g) ST_SCORE_BANKED {
    return st_score_current_worth(st_game_ship_tradein(g),g->credits,g->debt,
                                  g->game_over==ST_CAREER_CHARTERED);
}
int32_t st_career_points(const STGame *g) ST_SCORE_BANKED {
    return st_score_points(score_ending(g->game_over),g->days,st_career_worth(g),g->difficulty);
}
int32_t st_career_entry_points(const STHighScore *entry) ST_SCORE_BANKED {
    return st_score_points(entry->ending,entry->days,entry->worth,entry->difficulty);
}
uint8_t st_career_can_charter(const STGame *g) ST_SCORE_BANKED {
    return g && !g->game_over && !g->encounter.active && g->hull &&
           !g->debt && g->credits>=ST_CAREER_CHARTER_COST;
}
uint8_t st_career_finish(STGame *g,STHighScores *scores,uint8_t ending) ST_SCORE_BANKED {
    STHighScore result;
    if(!g || !scores || g->encounter.active)return 0;
    if(ending==ST_CAREER_RETIRED){
        if(g->game_over || !g->hull)return 0;
    }else if(ending==ST_CAREER_DEFEAT){
        if(g->game_over!=ST_CAREER_PENDING_DEFEAT)return 0;
    }else if(ending==ST_CAREER_CHARTERED){
        if(!st_career_can_charter(g))return 0;
        g->credits-=ST_CAREER_CHARTER_COST;
    }else return 0;

    g->game_over=ending;
    memset(&result,0,sizeof(result));
    strcpy(result.name,"COMMANDER");
    result.ending=score_ending(ending);
    result.difficulty=g->difficulty;
    result.days=g->days;
    result.worth=st_career_worth(g);
    (void)st_scores_insert(scores,&result);
    return 1;
}
