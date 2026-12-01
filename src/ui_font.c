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

/* Screen-local medium companion: bank-0 tiles 128..180.
 * Only use on screens that explicitly reserve this range: title (mural
 * and objects use bank 1), T7 hub (scenery bank 1, instruments 204+),
 * Market (commodity art 226+) and Port Report (plain text). Other
 * screens own and upload their own artwork. The ordinary ASCII font,
 * palette attributes, and all numeric cells stay unchanged.
 */
void st_ui_emphasis_load(void) __banked {
    VBK_REG=VBK_TILES;
    set_bkg_data(ST_UI_EMPHASIS_BASE,53u,ui_heading_tiles);
}
void st_ui_emphasize(uint8_t x,uint8_t row,uint8_t length) __banked {
    uint8_t tiles[20],i,t;
    if(!length || x>=20u || row>=18u)return;
    if(length>20u-x)length=20u-x;
    VBK_REG=VBK_TILES;
    get_bkg_tiles(x,row,length,1u,tiles);
    for(i=0u;i<length;i++){
        t=tiles[i];
        if(t>='A'-' ' && t<='Z'-' ')tiles[i]=ST_UI_EMPHASIS_BASE+t-('A'-' ');
        else if(t>='a'-' ' && t<='z'-' ')tiles[i]=ST_UI_EMPHASIS_BASE+26u+t-('a'-' ');
        else if(t==':'-' ')tiles[i]=ST_UI_EMPHASIS_BASE+52u;
    }
    set_bkg_tiles(x,row,length,1u,tiles);
}
