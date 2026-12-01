#ifndef STARPORT_CINEMATIC_H
#define STARPORT_CINEMATIC_H

#include <stdint.h>

#define ST_CINEMATIC_DURATION 48u

void st_cinematic_clear(void) __banked;
void st_cinematic_title(void) __banked;
void st_cinematic_arrival(uint8_t world, uint8_t player_ship) __banked;
/* wreck: 0 live, 1 settled wreck, 2 newly revealed wreck burst. */
void st_cinematic_contact(uint8_t kind,uint8_t action,uint8_t player_ship,uint8_t enemy_ship,uint8_t wreck) __banked;
void st_cinematic_round(uint8_t action) __banked;
/* Two bits per ship: shield loss=1, hull loss=2; publish only on reveal. */
void st_cinematic_impact(uint8_t flags) __banked;
void st_cinematic_gauges(uint16_t hull,uint16_t maximum,uint16_t shield,uint16_t capacity,uint8_t init) __banked;
void st_cinematic_tick(void) __banked;
uint8_t st_cinematic_reduced_motion(void) __banked;
void st_cinematic_toggle_motion(void) __banked;

#endif
