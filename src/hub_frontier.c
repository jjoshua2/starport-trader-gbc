/* T0 frontier settlement, using the same native renderer as T7.
 * GPL-2.0-or-later. */
#pragma bank 32
#include <gb/gb.h>
#include <gb/cgb.h>
#include "hub_landscape.h"
#include "frontier_port_tiles.h"
#define SPACE RGB(1,4,9)
static const palette_color_t terminal_inks[2][4]={
    {SPACE,RGB(12,8,5),RGB(23,16,8),RGB(31,27,19)},
    {SPACE,RGB(6,13,15),RGB(13,22,19),RGB(27,31,26)}
};
static const palette_color_t terminal_sky[4]={
    SPACE,RGB(11,9,12),RGB(21,17,16),RGB(31,29,24)
};
static const palette_color_t terminal_selected_ink[4]={
    SPACE,RGB(11,9,12),RGB(21,17,16),RGB(31,28,13)
};
/* Same local VRAM ownership, different ROM bank. No runtime bank
 * switching while the shared renderer is reading its data. */
#define ST_TERMINAL_TILES ST_FRONTIER_TILES
#define terminal_signs frontier_signs
#define terminal_selected frontier_selected
#define terminal_map frontier_map
#define terminal_attrs frontier_attrs
#define terminal_patterns frontier_patterns
#define terminal_plaques frontier_plaques
#define terminal_map_dma frontier_map_dma
#define terminal_attrs_dma frontier_attrs_dma
#define st_terminal_sign_focus st_frontier_sign_focus
#define st_restore_terminal_landscape st_restore_frontier_landscape
#include "hub_terminal_renderer.h"
void st_draw_frontier_landscape(uint8_t accent) __banked {
    draw_terminal(accent);
}
