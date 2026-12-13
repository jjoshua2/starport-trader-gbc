#ifndef STARPORT_MAIN_GAME_H
#define STARPORT_MAIN_GAME_H
#include <stdint.h>
#ifdef __SDCC
#define ST_MAIN_BANKED __banked
#else
#define ST_MAIN_BANKED
#endif
uint8_t st_checkpoint(uint8_t result) ST_MAIN_BANKED;
void st_main_loop(void) ST_MAIN_BANKED;
void st_auto_capture_begin(void);
uint8_t st_auto_capture_end(void);
#endif
