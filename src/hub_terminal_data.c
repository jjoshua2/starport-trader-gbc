/* Link this data-only object first in bank 29 for a 16-byte-aligned
 * ROM-direct GDMA source. No code or permanent WRAM. GPL-2.0-or-later. */
#pragma bank 29
#include <stdint.h>
#define ST_HUB_TERMINAL_DATA
#include "hub_landscape_tiles.h"
