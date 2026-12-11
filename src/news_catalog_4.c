/* Native newspaper catalog bank 69; GPL-2.0-or-later. */
#pragma bank 69
#include <gb/gb.h>
#include <gb/cgb.h>
#include "news.h"
#include "news_catalog_4_tiles.h"
void st_news_catalog_4(uint8_t picture) ST_GAME_BANKED {
    set_bkg_data(0u,30u,news_catalog[picture]);
}
