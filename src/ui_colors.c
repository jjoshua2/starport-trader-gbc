/* Semantic, per-tile CGB text palettes. GPL-2.0-or-later.
 * These roles share the scene's base background except the heading band.
 * No per-frame updates, no additional VRAM tiles, no new save state.
 */
#pragma bank 2
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include "ui_colors.h"

#define PAPER RGB(31,30,25)
#define SPACE RGB(1,4,9)
static const palette_color_t classic[5][4]={
    {RGB(3,8,15),RGB(12,18,22),RGB(24,27,27),PAPER},
    {PAPER,RGB(19,24,26),RGB(8,15,21),RGB(2,6,15)},
    {PAPER,RGB(19,25,19),RGB(5,15,9),RGB(1,9,4)},
    {PAPER,RGB(30,24,12),RGB(23,14,1),RGB(15,8,0)},
    {PAPER,RGB(29,19,20),RGB(20,6,10),RGB(11,0,6)}
};
static const palette_color_t navigator[5][4]={
    {RGB(4,11,17),RGB(10,18,24),RGB(21,27,28),RGB(29,31,30)},
    {SPACE,RGB(5,14,21),RGB(13,23,29),RGB(20,29,31)},
    {SPACE,RGB(6,15,10),RGB(10,23,14),RGB(17,31,21)},
    {SPACE,RGB(15,9,4),RGB(24,17,5),RGB(31,26,12)},
    {SPACE,RGB(16,6,8),RGB(25,12,13),RGB(31,18,19)}
};
/* One transient byte: zero cost to clear unaccented screens beyond the
 * call/branch. Clear only after a colorized screen, before drawing art. */
static uint8_t active;
/* GBDK 4.6.0 cls() clears the complete 32x32 map at 9800 and resets
 * its cursor. The game presents fixed 20x18 pages at SCX=SCY=0.
 * Title/loading still clear the whole map; no off-screen streaming.
 * Preserve the library behavior for any nonstandard display state.
 * The CGB-safe library VRAM writer waits for accessible STAT modes.
 * No LCD blanking, speed switch, interrupts or new RAM state. */
void st_ui_clear_screen(void) __banked {
#ifndef ST_UI_CLEAR_REFERENCE
    if(!SCX_REG && !SCY_REG && !(LCDC_REG&0x28u) && !(VBK_REG&1u)){
        fill_bkg_rect(0u,0u,20u,18u,0u);
        gotoxy(0u,0u);
        return;
    }
#endif
    cls();
}
void st_ui_colors_claim(void) __banked {active=1u;}
void st_ui_colors_begin(uint8_t dark) __banked {
    set_bkg_palette(1u,5u,dark?navigator[0]:classic[0]);
    active=1u;
}
void st_ui_color_row(uint8_t row,uint8_t role) __banked {
    if(row<18u && role>=ST_UI_HEADING && role<=ST_UI_DANGER)
        fill_bkg_rect_attributes(0u,row,20u,1u,role);
    VBK_REG=VBK_TILES;
}
void st_ui_colors_clear(uint8_t market_packet) __banked {
    if(active){
        /* The market publishes all other attributes, including the
         * Back keycap. Keep the location and instructions neutral. */
        if(market_packet){
            fill_bkg_rect_attributes(0u,1u,20u,1u,0u);
            fill_bkg_rect_attributes(0u,15u,20u,1u,0u);
        }else fill_bkg_rect_attributes(0u,0u,20u,18u,0u);
        VBK_REG=VBK_TILES;
        active=0u;
    }
}

#ifdef ST_ACHIEVEMENT_REVIEW
/* Restore the one temporary palette, not the scene's other seven. */
void st_ui_restore_dark_danger(void) __banked {set_bkg_palette(ST_UI_DANGER,1u,navigator[ST_UI_DANGER-1u]);}
#endif
