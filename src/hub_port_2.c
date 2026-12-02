/* T2 fortified trading town; shared native renderer. GPL-2.0-or-later. */
#pragma bank 41
#include <gb/gb.h>
#include <gb/cgb.h>
#include "hub_landscape.h"
#include "port_2_tiles.h"
#define SPACE RGB(1,4,9)
static const palette_color_t terminal_inks[2][4]={
    {SPACE,RGB(11,9,8),RGB(22,17,12),RGB(31,28,20)},
    {SPACE,RGB(8,10,14),RGB(17,20,22),RGB(30,31,27)}
};
static const palette_color_t terminal_sky[4]={SPACE,RGB(10,10,12),RGB(20,19,18),RGB(31,29,23)};
static const palette_color_t terminal_selected_ink[4]={SPACE,RGB(10,10,12),RGB(20,19,18),RGB(31,28,13)};
#define ST_TERMINAL_TILES ST_PORT_2_TILES
#define ST_PORT_PREFIX port_2_
#define ST_PORT_FUNCTION_PREFIX st_port_2_
#include "hub_regional_renderer.h"
