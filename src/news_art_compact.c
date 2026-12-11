/* Compact newspaper illustrations for 32/64-bank diagnostic ROMs.
 * Keep the 9,600-byte table out of equipment/port bank 22 and
 * market/vista bank 25. Bank 26 holds the third approach vista
 * (5,708 linked bytes in the tested market production map).
 * The caller selects VRAM bank 1 and owns palette/map publication.
 * GPL-2.0-or-later. */
#pragma bank 26
#include <gb/gb.h>
#include <gb/cgb.h>
#include "news_art.h"
#include "news_art_tiles.h"
void st_news_compact_upload(uint8_t kind) ST_GAME_BANKED {
    set_bkg_data(0u,30u,news_cuts[kind]);
}
