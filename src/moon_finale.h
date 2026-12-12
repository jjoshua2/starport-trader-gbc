/* Transient Utopia settlement presentation. GPL-2.0-or-later. */
#ifndef ST_MOON_FINALE_H
#define ST_MOON_FINALE_H
#include <stdint.h>
void st_moon_finale_begin(void) __banked;
uint8_t st_moon_finale_poll(uint8_t hit) __banked;
void st_moon_finale_summary(void) __banked;
#ifdef ST_ACHIEVEMENT_REVIEW
void st_moon_summary_header(void) __banked;
#endif
#endif
