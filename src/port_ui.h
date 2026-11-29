#ifndef STARPORT_PORT_UI_H
#define STARPORT_PORT_UI_H

#include "game.h"

void st_draw_port_report(const STGame *game) __banked;
void st_draw_flight_help(void) __banked;
void st_draw_beacon(const STGame *game, uint8_t feedback) __banked;
void st_draw_habitat(const STGame *game) __banked;
void st_draw_crew(const STGame *game,uint8_t selected,uint8_t feedback) __banked;

#endif
