/* Shared original native lettering; retain the console's ASCII-to-tile
 * contract (32..126 -> 0..94), including lower case and punctuation.
 * Bank 0 glyphs are loaded once after console initialization; murals use
 * bank 1 and other screen-local bank-0 art starts outside these tiles.
 * GPL-2.0-or-later. */
#pragma bank 31
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include "ui_font.h"
#include "ui_font_tiles.h"
void st_load_ui_font(void) __banked {
    VBK_REG=VBK_TILES;
    /* GBDK 4.6.0 cls() only clears the map. Its lazy font initialization
     * occurs in the first setchar/putchar call; perform that first so the
     * IBM glyph upload cannot overwrite our candidate later. Preserve the
     * original encoding table and tile IDs. No extra font handle, no
     * switchable-bank pointer retained by the console. */
    gotoxy(0u,0u);
    setchar(' ');
    VBK_REG=VBK_TILES;
    set_bkg_data(0u,95u,ui_font_tiles);
}
