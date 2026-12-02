/* T6 advanced metropolitan port; shared native renderer. GPL-2.0-or-later. */
#pragma bank 45
#include <gb/gb.h>
#include <gb/cgb.h>
#include "hub_landscape.h"
#include "port_6_tiles.h"
#define SPACE RGB(1,4,9)
static const palette_color_t terminal_inks[2][4]={
    {SPACE,RGB(8,8,18),RGB(18,17,27),RGB(31,27,26)},
    {SPACE,RGB(4,13,20),RGB(10,23,28),RGB(23,31,31)}
};
static const palette_color_t terminal_sky[4]={SPACE,RGB(8,10,22),RGB(16,21,29),RGB(28,30,31)};
static const palette_color_t terminal_selected_ink[4]={SPACE,RGB(8,10,22),RGB(16,21,29),RGB(31,28,13)};
#define ST_TERMINAL_TILES ST_PORT_6_TILES
#define ST_PORT_PREFIX port_6_
#define ST_PORT_FUNCTION_PREFIX st_port_6_
#include "hub_regional_renderer.h"
