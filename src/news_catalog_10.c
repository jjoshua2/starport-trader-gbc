/* Native newspaper catalog bank 75; GPL-2.0-or-later. */
#pragma bank 75
#include <gb/gb.h>
#include <gb/cgb.h>
#include "news.h"
#include "news_catalog_10_tiles.h"
void st_news_catalog_10(uint8_t picture) ST_GAME_BANKED {
    set_bkg_data(0u,30u,news_catalog[picture]);
}
