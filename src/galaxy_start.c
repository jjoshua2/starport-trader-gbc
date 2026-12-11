/* Relocate the cold initial-port search in the achievement review ROM.
 * The ordinary build keeps the same implementation in galaxy.c.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifdef ST_ACHIEVEMENT_REVIEW
#ifdef __SDCC
#pragma bank 77
#else
#include <assert.h>
#endif
#include <string.h>
#include "galaxy_grid_internal.h"
#include "galaxy_start_impl.h"
#endif
