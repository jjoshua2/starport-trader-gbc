/* Native newspaper catalog bank 68; GPL-2.0-or-later. */
#pragma bank 68
#include <gb/gb.h>
#include <gb/cgb.h>
#include "news.h"
#include "news_catalog_3_tiles.h"
void st_news_catalog_3(uint8_t picture) ST_GAME_BANKED {
    set_bkg_data(0u,30u,news_catalog[picture]);
}
