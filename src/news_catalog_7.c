/* Native newspaper catalog bank 72; GPL-2.0-or-later. */
#pragma bank 72
#include <gb/gb.h>
#include <gb/cgb.h>
#include "news.h"
#include "news_catalog_7_tiles.h"
void st_news_catalog_7(uint8_t picture) ST_GAME_BANKED {
    set_bkg_data(0u,30u,news_catalog[picture]);
}
