/* Original native finance art, in ROM bank18.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 18
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "ui_colors.h"
#include "bank_hall_tiles.h"
#ifdef ST_BANK_MEDIUM_HEADINGS
#include "ui_font.h"
#if ST_BANK_HALL_COUNT > ST_BANK_MEDIUM_FIRST
#error Bank hall art overlaps medium heading tiles
#endif
/* Only the actual title uses the extra font; blank/padded cells and
 * ordinary text stay in bank 0. The bank-1 badge and mural stay intact. */
static uint8_t medium_tile(uint8_t c){
    if(c>='a' && c<='z')c-='a'-'A';
    return c>='A' && c<='Z' ? ST_BANK_MEDIUM_FIRST+c-'A' : ST_BANK_MEDIUM_SPACE;
}
void st_finance_medium_heading(const char *label) __banked {
    uint8_t tiles[20],n=0u;
    while(n<20u && *label)tiles[n++]=medium_tile((uint8_t)*label++);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,3u,n,1u,tiles);
    fill_bkg_rect_attributes(0u,3u,n,1u,ST_UI_HEADING|8u);
    VBK_REG=VBK_TILES;
}
#endif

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
/* Every branch uses the actual current system as its sign. All 120
 * original names fit (longest: 10 characters) with the Bank suffix,
 * even beside the existing three-cell mark on detail pages.
 * Write the whole row in one transfer; no printf or console wrapping. */
static void finance_heading(const char *world){
    static const char suffix[]=" Bank";
    uint8_t tiles[20]={0},n=0u,i;
    while(n<12u && *world)tiles[n++]=(uint8_t)(*world++-' ');
    for(i=0u;i<5u;i++)tiles[n++]=(uint8_t)(suffix[i]-' ');
#ifdef ST_BANK_MEDIUM_HEADINGS
    /* Load only once per complete finance page, before drawing its art. */
    st_ui_load_bank_medium_caps();
    for(i=0u;i<n;i++)tiles[i]=medium_tile(tiles[i]+' ');
#endif
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,0u,20u,1u,tiles);
    /* draw() has already cleared the map; row 1 is blank on detail
     * screens and overwritten by the ceiling on the hall. */
    st_ui_color_row(0u,ST_UI_HEADING);
#ifdef ST_BANK_MEDIUM_HEADINGS
    fill_bkg_rect_attributes(0u,0u,n,1u,ST_UI_HEADING|8u);
    VBK_REG=VBK_TILES;
#endif
}
void st_finance_begin(const char *world) __banked {
    static const uint8_t tiles[]={0u,1u,2u};
    set_bkg_palette(0u,1u,finance_text);
    st_ui_colors_begin(1u);
    set_bkg_palette(6u,1u,finance_ink);
    finance_heading(world);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,3u,finance_mark);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(17u,0u,3u,1u,tiles);
    fill_bkg_rect_attributes(17u,0u,3u,1u,14u);
    VBK_REG=VBK_TILES;
    st_ui_color_row(3u,ST_UI_HEADING);
    st_ui_color_row(17u,ST_UI_HEADING);
}

/* Full-width native vault hall with integrated account-panel rails. The
 * scene is static and uses only cosmetic art; no account or RNG reads.
 * Tile zero is the rail, so the text-only cells remain independently
 * legible in the 18-column lower panel. All art resides in VRAM bank 1. */
void st_finance_hall(const char *world) __banked {
    static const palette_color_t hall_inks[2][4]={
        {RGB(1,4,9),RGB(10,8,7),RGB(21,16,8),RGB(31,27,16)},
        {RGB(1,4,9),RGB(5,13,20),RGB(12,22,26),RGB(24,31,29)}
    };
    set_bkg_palette(0u,1u,finance_text);
    st_ui_colors_begin(1u);
    set_bkg_palette(6u,2u,hall_inks[0]);
    finance_heading(world);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,ST_BANK_HALL_COUNT,bank_hall_patterns);
    set_bkg_tiles(0u,1u,20u,7u,bank_hall_attrs);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,1u,20u,7u,bank_hall_map);
    fill_bkg_rect(0u,8u,1u,10u,0u);
    fill_bkg_rect(19u,8u,1u,10u,0u);
    fill_bkg_rect_attributes(0u,8u,1u,10u,15u);
    fill_bkg_rect_attributes(19u,8u,1u,10u,47u);
    VBK_REG=VBK_TILES;
}
