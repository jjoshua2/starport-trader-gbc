/* T3 early industrial settlement; shared native renderer. GPL-2.0-or-later. */
#pragma bank 42
#include <gb/gb.h>
#include <gb/cgb.h>
#include "hub_landscape.h"
#include "port_3_tiles.h"
#define SPACE RGB(1,4,9)
static const palette_color_t terminal_inks[2][4]={
    {SPACE,RGB(12,7,5),RGB(23,14,9),RGB(31,26,16)},
    {SPACE,RGB(9,12,14),RGB(18,21,18),RGB(31,30,22)}
};
static const palette_color_t terminal_sky[4]={SPACE,RGB(13,9,10),RGB(23,18,17),RGB(31,28,21)};
static const palette_color_t terminal_selected_ink[4]={SPACE,RGB(13,9,10),RGB(23,18,17),RGB(31,28,13)};
#define ST_TERMINAL_TILES ST_PORT_3_TILES
#define ST_PORT_PREFIX port_3_
#define ST_PORT_FUNCTION_PREFIX st_port_3_
#include "hub_regional_renderer.h"
