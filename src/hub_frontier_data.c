/* Link first in bank 32: all three ROM-direct DMA sources are aligned
 * by their sixteen-byte-multiple lengths. GPL-2.0-or-later. */
#pragma bank 32
#include <stdint.h>
#define ST_FRONTIER_DATA
#include "frontier_port_tiles.h"
