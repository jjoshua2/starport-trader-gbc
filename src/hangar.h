#ifndef STARPORT_HANGAR_H
#define STARPORT_HANGAR_H

#include <stdint.h>
#include "game.h"

#define ST_FLIGHT_SHIP_TILES 6u

void st_clear_ship_portrait(void) __banked;
void st_draw_ship_portrait(uint8_t ship_type) __banked;
void st_draw_dock_view(const STGame *game,uint8_t row) __banked;
void st_upload_ship_sprite(uint8_t ship_type, uint8_t tile, uint8_t palette) __banked;

/* Reuse the native hull silhouette with the encounter faction palette. */
void st_upload_enemy_sprite(uint8_t ship_type,uint8_t tile) __banked;
#endif
