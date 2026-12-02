/* T1 agricultural village; shared native renderer. GPL-2.0-or-later. */
#pragma bank 40
#include <gb/gb.h>
#include <gb/cgb.h>
#include "hub_landscape.h"
#include "port_1_tiles.h"
#define SPACE RGB(1,4,9)
static const palette_color_t terminal_inks[2][4]={
    {SPACE,RGB(6,12,6),RGB(15,22,9),RGB(30,31,17)},
    {SPACE,RGB(8,12,8),RGB(15,21,15),RGB(29,31,25)}
};
static const palette_color_t terminal_sky[4]={SPACE,RGB(9,13,8),RGB(18,23,12),RGB(31,30,22)};
static const palette_color_t terminal_selected_ink[4]={SPACE,RGB(9,13,8),RGB(18,23,12),RGB(31,28,13)};
#define ST_TERMINAL_TILES ST_PORT_1_TILES
#define ST_PORT_PREFIX port_1_
#define ST_PORT_FUNCTION_PREFIX st_port_1_
#include "hub_regional_renderer.h"
