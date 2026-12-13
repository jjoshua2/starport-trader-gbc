#ifndef STARPORT_PORT_UI_H
#define STARPORT_PORT_UI_H

#include "game.h"

void st_draw_flight_options(const STGame *game,uint8_t selected) __banked;
void st_move_flight_option(const STGame *g,uint8_t previous,uint8_t selected) __banked;
void st_update_flight_option(const STGame *game,uint8_t selected) __banked;
void st_draw_resource_line(uint8_t row,uint8_t resource) __banked;
void st_terminal_details(uint8_t stocked,uint8_t urgent,uint8_t notices) __banked;
void st_draw_port_report(const STGame *game) __banked;
void st_flight_help_begin(uint8_t combat) __banked;
/* RENDERED keeps the current page's tiles/palettes resident; other results
 * retain full drawing, including after a settings change or guide return. */
enum { ST_FLIGHT_HELP_REDRAW,ST_FLIGHT_HELP_BACK,ST_FLIGHT_HELP_CHANGED,
       ST_FLIGHT_HELP_RENDERED };
uint8_t st_flight_help_key(STGame *g,uint8_t key) __banked;
void st_draw_flight_help(const STGame *g) __banked;
void st_restore_cartridge_options(void) __banked;
void st_save_cartridge_options(void) __banked;

#endif
