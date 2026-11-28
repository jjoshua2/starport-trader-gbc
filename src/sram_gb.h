#ifndef STARPORT_SRAM_GB_H
#define STARPORT_SRAM_GB_H
#include "game.h"
uint8_t st_sram_load(STGame *g);
uint8_t st_sram_has_save(void);
void st_sram_save(const STGame *g);
#endif
