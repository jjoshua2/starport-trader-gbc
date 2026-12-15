/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_RESOURCE_PREVIEW_H
#define ST_RESOURCE_PREVIEW_H
#include "game.h"
/* Each track owns five consecutive bank-0 tiles. Use palette 6 on the
 * navigator and service pages, 0 on the quantity panel. */
void st_resource_track(uint8_t x,uint8_t y,uint8_t base,uint8_t palette,
    uint16_t now,uint16_t after,uint16_t cap) ST_GAME_BANKED;
#endif
