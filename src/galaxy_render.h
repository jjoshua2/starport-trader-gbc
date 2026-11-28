#ifndef STARPORT_GALAXY_RENDER_H
#define STARPORT_GALAXY_RENDER_H
#include "game.h"
#if defined(__SDCC)
#define ST_RENDER_BANKED __banked
#else
#define ST_RENDER_BANKED
#endif
void st_draw_galaxy_map(const STGame *game,uint8_t destination) ST_RENDER_BANKED;
#endif
