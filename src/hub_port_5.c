/* T5 modern commercial port; shared native renderer. GPL-2.0-or-later. */
#pragma bank 44
#include <gb/gb.h>
#include <gb/cgb.h>
#include "hub_landscape.h"
#include "port_5_tiles.h"
#define SPACE RGB(1,4,9)
static const palette_color_t terminal_inks[2][4]={
    {SPACE,RGB(6,11,16),RGB(15,21,25),RGB(30,30,26)},
    {SPACE,RGB(5,14,19),RGB(11,24,27),RGB(24,31,31)}
};
static const palette_color_t terminal_sky[4]={SPACE,RGB(8,12,19),RGB(17,21,27),RGB(29,31,31)};
static const palette_color_t terminal_selected_ink[4]={SPACE,RGB(8,12,19),RGB(17,21,27),RGB(31,28,13)};
#define ST_TERMINAL_TILES ST_PORT_5_TILES
#define ST_PORT_PREFIX port_5_
#define ST_PORT_FUNCTION_PREFIX st_port_5_
#include "hub_regional_renderer.h"
