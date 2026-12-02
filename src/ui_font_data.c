/* Data-only object first in ROM bank 31, so both exact glyph arrays
 * begin on 16-byte boundaries. The chart retains its own bank-local
 * static copies. GPL-2.0-or-later. */
#pragma bank 31
#include <stdint.h>
#define ST_UI_FONT_DATA
#include "ui_font_tiles.h"
