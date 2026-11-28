/* Space Trader 1.2.2 GetScore and EndOfGame high scores.
 * Original (C) 2000-2005 Pieter Spronck; GPL-2.0-or-later adaptation.
 */
#ifndef STARPORT_SCORE_RULES_H
#define STARPORT_SCORE_RULES_H
#include <stdint.h>
#ifdef __SDCC
#define ST_SCORE_BANKED __banked
#else
#define ST_SCORE_BANKED
#endif
#define ST_SCORE_HIGHSCORES 3u
#define ST_SCORE_MAX_NAME 20u
#define ST_SCORE_MOON_COST 500000L
#define ST_SCORE_KILLED 0u
#define ST_SCORE_RETIRED 1u
#define ST_SCORE_MOON 2u
typedef struct {
    char name[ST_SCORE_MAX_NAME+1u];
    uint8_t ending, difficulty;
    uint16_t days;
    int32_t worth;
} STHighScore;
typedef struct {
    STHighScore entries[ST_SCORE_HIGHSCORES];
} STHighScores;
int32_t st_score_current_worth(int32_t ship_with_cargo, uint32_t credits,
                               uint32_t debt, uint8_t moon_bought) ST_SCORE_BANKED;
int32_t st_score_points(uint8_t ending,uint16_t days,int32_t worth,
                        uint8_t difficulty) ST_SCORE_BANKED;
void st_scores_clear(STHighScores *scores) ST_SCORE_BANKED;
/* Returns inserted index 0..2, or -1 if not ranked / invalid. */
int8_t st_scores_insert(STHighScores *scores,const STHighScore *entry) ST_SCORE_BANKED;
#endif
