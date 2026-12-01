/* Original native finance art, separate from bank-2 transaction UI.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 18
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "ui_colors.h"

/* A screen-local native credit-vault mark, not a gameplay indicator.
 * Keep all existing amount rows and reserve the right three heading cells
 * for art. Bank-1 tile data leaves the console font untouched. */
static const palette_color_t finance_text[4]={
    RGB(1,4,9),RGB(7,13,19),RGB(20,23,25),RGB(31,29,22)
};
static const palette_color_t finance_ink[4]={
    RGB(4,11,17),RGB(13,9,6),RGB(24,19,9),RGB(31,29,18)
};
static const uint8_t finance_mark[48]={
    0x00,0x1e,0x1e,0x21,0x3e,0x5d,0x32,0x5d,0x3e,0x5d,0x3e,0x41,0x00,0x3e,0x00,0x00,0x7e,0x7e,0x7e,0x42,0x7e,0x5a,0x7e,0x42,0x7e,0x5a,0x7e,0x42,0x7e,0x7e,0x00,0x00,0x00,0x78,0x78,0x84,0x7c,0xba,0x64,0xba,0x7c,0xba,0x7c,0x82,0x00,0x7c,0x00,0x00
};
void st_finance_begin(void) __banked {
    static const uint8_t tiles[]={0u,1u,2u};
    set_bkg_palette(0u,1u,finance_text);
    st_ui_colors_begin(1u);
    set_bkg_palette(6u,1u,finance_ink);
    fill_bkg_rect(0u,0u,20u,1u,0u);
    gotoxy(0,0);printf("FINANCE TERMINAL");
    st_ui_color_row(0u,ST_UI_HEADING);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,3u,finance_mark);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(17u,0u,3u,1u,tiles);
    fill_bkg_rect_attributes(17u,0u,3u,1u,14u);
    VBK_REG=VBK_TILES;
    st_ui_color_row(3u,ST_UI_HEADING);
    st_ui_color_row(17u,ST_UI_HEADING);
}
