#ifndef STARPORT_SRAM_GB_H
#define STARPORT_SRAM_GB_H
#include "save_codec.h"
uint8_t st_sram_load(STGame *g);
uint8_t st_sram_load_scores(STHighScores *scores);
uint8_t st_sram_save_status(void);
void st_sram_save(const STGame *g);
void st_sram_save_profile(const STGame *g, const STHighScores *scores);
uint8_t st_sram_load_preferences(void);
void st_sram_save_preferences(uint8_t flags);
#endif
