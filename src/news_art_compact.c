/* Compact newspaper illustrations for 32/64-bank diagnostic ROMs.
 * Keep the 9,600-byte table out of equipment/port bank 22. Bank 25
 * contains the second approach vista (5,820 linked bytes in #396).
 * The caller selects VRAM bank 1 and owns palette/map publication.
 * GPL-2.0-or-later. */
#pragma bank 25
#include <gb/gb.h>
#include <gb/cgb.h>
#include "news_art.h"
#include "news_art_tiles.h"
void st_news_compact_upload(uint8_t kind) ST_GAME_BANKED {
    set_bkg_data(0u,30u,news_cuts[kind]);
}
