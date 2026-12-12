/* Career results and rankings for Starport Trader. */
#ifndef STARPORT_CAREER_H
#define STARPORT_CAREER_H
#include "game.h"
#include "score_rules.h"

#define ST_CAREER_PENDING_DEFEAT 1u /* Existing battle and v5 save state. */
#define ST_CAREER_RETIRED 2u
#define ST_CAREER_DEFEAT 3u
#define ST_CAREER_CHARTERED 4u /* Completed result in expanded-preview v7 saves. */

/* Bounded ASCII name validation and copying; trim outer spaces. */
uint8_t st_career_name_valid(const char *name) ST_SCORE_BANKED;
uint8_t st_career_copy_name(char *dest,const char *src) ST_SCORE_BANKED;
/* Returns 1 on completion, even if the result did not rank. */
uint8_t st_career_finish(STGame *game, STHighScores *scores, uint8_t ending) ST_SCORE_BANKED;
int32_t st_career_worth(const STGame *game) ST_SCORE_BANKED;
int32_t st_career_points_for_worth(const STGame *game,int32_t worth) ST_SCORE_BANKED;
int32_t st_career_points(const STGame *game) ST_SCORE_BANKED;
int32_t st_career_entry_points(const STHighScore *entry) ST_SCORE_BANKED;
#endif
