#ifndef STARPORT_PORT_UI_H
#define STARPORT_PORT_UI_H

#include "game.h"

void st_draw_flight_options(const STGame *game,uint8_t selected) __banked;
void st_move_flight_option(const STGame *g,uint8_t previous,uint8_t selected) __banked;
void st_update_flight_option(const STGame *game,uint8_t selected) __banked;
void st_draw_resource_line(uint8_t row,uint8_t resource) __banked;
void st_draw_port_report(const STGame *game) __banked;
void st_draw_flight_help(void) __banked;
void st_restore_cartridge_options(void) __banked;
void st_save_cartridge_options(void) __banked;

#endif
