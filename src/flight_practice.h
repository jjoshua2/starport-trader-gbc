/* Optional training, entirely separate from STGame and save storage. */
#ifndef ST_FLIGHT_PRACTICE_H
#define ST_FLIGHT_PRACTICE_H
#include <stdint.h>
void st_practice_begin(void) __banked;
void st_practice_end(void) __banked;
uint8_t st_practice_active(void) __banked;
#if defined(ST_ACHIEVEMENT_SAVE_LAB) || defined(ST_ACHIEVEMENT_LAB)
/* One-shot actual completion, not simply entering/exiting the guide. */
uint8_t st_practice_take_completed(void) __banked;
#endif
/* Return 1 if the training page was drawn. */
uint8_t st_practice_draw(void) __banked;
/* 0 = inactive, 1 = input consumed/partial draw, 2 = full redraw. */
uint8_t st_practice_poll(uint8_t keys,uint8_t hit) __banked;
uint8_t st_practice_repeat(void) __banked;
#endif
