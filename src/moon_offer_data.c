/* First, data-only object in ROM bank 32 for 16-byte alignment. */
#pragma bank 32
#include <stdint.h>
#define ST_MOON_OFFER_DEFINE
#include "moon_offer_tiles.h"
#ifdef ST_WIDE_JAREK_OFFER
#define ST_JAREK_OFFER_DEFINE
#include "jarek_offer_tiles.h"
#endif
