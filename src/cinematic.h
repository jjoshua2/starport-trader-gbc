#ifndef STARPORT_CINEMATIC_H
#define STARPORT_CINEMATIC_H

#include <stdint.h>

#define ST_CINEMATIC_DURATION 48u

void st_cinematic_clear(void) __banked;
void st_cinematic_title(void) __banked;
void st_cinematic_arrival(uint8_t world, uint8_t player_ship) __banked;
void st_cinematic_contact(uint8_t kind,uint8_t action,uint8_t player_ship,uint8_t enemy_ship) __banked;
void st_cinematic_round(uint8_t action) __banked;
void st_cinematic_tick(void) __banked;
uint8_t st_cinematic_reduced_motion(void) __banked;
void st_cinematic_toggle_motion(void) __banked;

#endif
