/* T4 industrial complex; shared native renderer. GPL-2.0-or-later. */
#pragma bank 43
#include <gb/gb.h>
#include <gb/cgb.h>
#include "hub_landscape.h"
#include "port_4_tiles.h"
#define SPACE RGB(1,4,9)
static const palette_color_t terminal_inks[2][4]={
    {SPACE,RGB(10,9,12),RGB(21,17,19),RGB(31,26,16)},
    {SPACE,RGB(7,13,16),RGB(16,21,23),RGB(28,31,27)}
};
static const palette_color_t terminal_sky[4]={SPACE,RGB(9,10,13),RGB(19,18,21),RGB(30,28,24)};
static const palette_color_t terminal_selected_ink[4]={SPACE,RGB(9,10,13),RGB(19,18,21),RGB(31,28,13)};
#define ST_TERMINAL_TILES ST_PORT_4_TILES
#define ST_PORT_PREFIX port_4_
#define ST_PORT_FUNCTION_PREFIX st_port_4_
#include "hub_regional_renderer.h"
