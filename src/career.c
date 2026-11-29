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
static void complete_career(STGame *g,STHighScores *scores,uint8_t ending){
    STHighScore result;
    g->game_over=ending;
    memset(&result,0,sizeof(result));
    strcpy(result.name,"COMMANDER");
    result.ending=score_ending(ending);
    result.difficulty=g->difficulty;
    result.days=g->days;
    result.worth=st_career_worth(g);
    (void)st_scores_insert(scores,&result);
}
uint8_t st_career_finish(STGame *g,STHighScores *scores,uint8_t ending) ST_SCORE_BANKED {
    if(!g || !scores || g->encounter.active)return 0;
    if(ending==ST_CAREER_RETIRED){
        if(g->game_over || !g->hull)return 0;
    }else if(ending==ST_CAREER_DEFEAT){
        if(g->game_over!=ST_CAREER_PENDING_DEFEAT)return 0;
    }else return 0;
    complete_career(g,scores,ending);
    return 1;
}
uint8_t st_career_buy_habitat(STGame *g,STHighScores *scores) ST_SCORE_BANKED {
    if(!g || !scores || g->encounter.active || g->game_over || !g->hull ||
       g->debt || g->credits<ST_HABITAT_COST)return 0;
    g->credits-=ST_HABITAT_COST;
    complete_career(g,scores,ST_CAREER_CHARTERED);
    return 1;
}
