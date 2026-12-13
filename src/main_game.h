#ifndef STARPORT_MAIN_GAME_H
#define STARPORT_MAIN_GAME_H
#include <stdint.h>
#ifdef __SDCC
#define ST_MAIN_BANKED __banked
#else
#define ST_MAIN_BANKED
#endif
uint8_t st_checkpoint(uint8_t result) ST_MAIN_BANKED;
/* Retry the already-generated captain; Cancel restores the committed
 * slot's metadata. Gameplay starts only after this first active save. */
uint8_t st_initial_checkpoint(void) ST_MAIN_BANKED;
/* The career has already finished in WRAM. Retain that one result until
 * its atomic checkpoint succeeds or the player confirms discarding it. */
void st_result_checkpoint(uint8_t cue) ST_MAIN_BANKED;
uint8_t st_result_key(uint8_t key) ST_MAIN_BANKED;
void st_main_loop(void) ST_MAIN_BANKED;
void st_auto_capture_begin(void);
uint8_t st_auto_capture_end(void);
#endif
