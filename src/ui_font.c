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

/* Page-local bank-1 uppercase set; the caller owns the attributes and
 * claims cleanup through st_ui_colors_begin. Never use on a mural or
 * chart whose bank-1 tiles must remain resident. ASCII tile IDs remain
 * unchanged; only explicit heading cells select the alternate bank.
 */
void st_ui_heading_caps(uint8_t x,uint8_t row,uint8_t length,uint8_t role) __banked {
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,1u,ui_font_tiles);
    set_bkg_data('A'-' ',26u,ui_heading_tiles);
    VBK_REG=VBK_TILES;
    fill_bkg_rect_attributes(x,row,length,1u,role|8u);
    VBK_REG=VBK_TILES;
}

#ifdef ST_BANK_MEDIUM_HEADINGS
void st_ui_load_bank_medium_caps(void) __banked {
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(ST_BANK_MEDIUM_FIRST,26u,ui_heading_tiles);
    set_bkg_data(ST_BANK_MEDIUM_SPACE,1u,ui_font_tiles);
    VBK_REG=VBK_TILES;
}
#endif
