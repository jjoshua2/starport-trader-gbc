/* Original flight console illustrations. GPL-2.0-or-later. */
#ifndef ST_APPROACH_H
#define ST_APPROACH_H
#include <stdint.h>
void st_genesis(void) __banked;
void st_sunset(uint8_t row) __banked;
void st_hull_mark(uint8_t percent) __banked;
enum { ART_DOCK, ART_WATER, ART_ROUTE, ART_LASER, ART_DRONE, ART_SAVE };
void st_practice_panel(uint8_t art,uint8_t row) __banked;
enum { ST_VAULT, ST_CAPSULE, ST_TRACKER, ST_SWITCHES, ST_INTERCEPT, ST_BUTTONS };
void st_panel(uint8_t kind,uint8_t row) __banked;
#endif
