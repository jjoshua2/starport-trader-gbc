#ifndef STARPORT_SRAM_GB_H
#define STARPORT_SRAM_GB_H
#include "game.h"
#include "score_rules.h"
uint8_t st_sram_load(STGame *g);
uint8_t st_sram_load_scores(STHighScores *scores);
uint8_t st_sram_has_save(void);
void st_sram_save(const STGame *g);
void st_sram_save_profile(const STGame *g, const STHighScores *scores);
#endif
