/* Data-only chart font module, first in ROM bank 21's link order.
 * The canonical generated glyphs are shared, not copied or reauthored.
 * GPL-2.0-or-later. */
#pragma bank 21
#include <stdint.h>
#define ST_UI_FONT_EXTERNAL_DEFINITION
#define ui_font_tiles st_local_thin_tiles
#define ui_heading_tiles st_local_medium_tiles
#include "ui_font_tiles.h"
