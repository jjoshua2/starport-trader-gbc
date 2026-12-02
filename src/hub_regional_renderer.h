/* Instantiated in each regional art ROM bank. No cross-bank data pointers.
 * Both the DMA path and cursor/report paths use the approved common
 * renderer; only the data/palette and exported names vary. GPL-2.0-or-later. */
#define ST_PORT_JOIN_(a,b) a##b
#define ST_PORT_JOIN(a,b) ST_PORT_JOIN_(a,b)
#define ST_PORT_DATA_SYMBOL(name) ST_PORT_JOIN(ST_PORT_PREFIX,name)
#define ST_PORT_FUNCTION(name) ST_PORT_JOIN(ST_PORT_FUNCTION_PREFIX,name)
#define terminal_signs ST_PORT_DATA_SYMBOL(signs)
#define terminal_selected ST_PORT_DATA_SYMBOL(selected)
#define terminal_map ST_PORT_DATA_SYMBOL(map)
#define terminal_attrs ST_PORT_DATA_SYMBOL(attrs)
#define terminal_patterns ST_PORT_DATA_SYMBOL(patterns)
#define terminal_plaques ST_PORT_DATA_SYMBOL(plaques)
#define terminal_map_dma ST_PORT_DATA_SYMBOL(map_dma)
#define terminal_attrs_dma ST_PORT_DATA_SYMBOL(attrs_dma)
#define st_terminal_sign_focus ST_PORT_FUNCTION(focus)
#define st_restore_terminal_landscape ST_PORT_FUNCTION(restore)
#include "hub_terminal_renderer.h"
void ST_PORT_FUNCTION(draw)(uint8_t accent) __banked {draw_terminal(accent);}
