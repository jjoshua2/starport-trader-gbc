/* Native newspaper catalog bank 66; GPL-2.0-or-later. */
#pragma bank 66
#include <gb/gb.h>
#include <gb/cgb.h>
#include "news.h"
#include "news_catalog_1_tiles.h"
void st_news_catalog_1(uint8_t picture) ST_GAME_BANKED {
    set_bkg_data(0u,30u,news_catalog[picture]);
}
