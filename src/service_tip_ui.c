/* Native service-tip art and text, separate from the hot dashboard.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma bank 4
#include "ui_controls.h"
#include "console_art.h"
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "service_ui.h"
#include "ui_colors.h"
/* Original 2bpp service pictograms and native CGB palette bands.
 * Console font remains intact. All attributes are cleared on leaving. */
static const uint8_t tip_icons[128]={
    0x00,0x00,0x1f,0x1f,0x20,0x3f,0x2f,0x30,0x2f,0x30,0x20,0x3f,0x3f,0x3f,0x20,0x3f,0x00,0x00,0xc0,0xc0,0x60,0xe0,0x60,0xe0,0x78,0xf8,0x6c,0xe4,0xec,0xe4,0x6c,0xe4,0x20,0x3f,0x20,0x3f,0x20,0x3f,0x20,0x3f,0x3f,0x3f,0x3f,0x3f,0x00,0x00,0x00,0x00,0x6c,0xe4,0x6c,0xe4,0x6c,0xe4,0x6c,0xe4,0xec,0xec,0xf8,0xf8,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x01,0x01,0x01,0x01,0x01,0x03,0x03,0x04,0x07,0x00,0x00,0x66,0x66,0x9a,0xfe,0x02,0xfe,0x06,0xfe,0x88,0xf8,0x18,0xf8,0x30,0xf0,0x08,0x0f,0x10,0x1f,0x21,0x3f,0x43,0x7f,0x46,0x7e,0x7c,0x7c,0x38,0x38,0x00,0x00,0x60,0xe0,0xc0,0xc0,0x80,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
};
static const palette_color_t tip_colors[3][4]={
    {RGB(3,8,13),RGB(12,19,23),RGB(23,27,28),RGB(31,31,27)},
    {RGB(1,4,9),RGB(8,20,20),RGB(29,19,5),RGB(27,31,28)},
    {RGB(4,11,10),RGB(14,23,20),RGB(24,29,20),RGB(31,31,27)}
};
void st_clear_service_tip(void) ST_GAME_BANKED {
    fill_bkg_rect_attributes(0u,2u,20u,16u,0u);
}
void st_draw_service_tip(const STGame *g,uint8_t yes) ST_GAME_BANKED {
    uint8_t fuel=st_service_tip_pending(g)==ST_SERVICE_FUEL;
    static const uint8_t icon_tiles[4]={200u,201u,202u,203u};
    st_ui_colors_claim();
    set_bkg_palette(5u,3u,tip_colors[0]);
    set_bkg_data(200u,4u,tip_icons+(fuel?0u:64u));
    set_bkg_tiles(1u,5u,2u,2u,icon_tiles);
    fill_bkg_rect_attributes(1u,5u,2u,2u,6u);
    st_console_heading(0u,ST_HEAD_SERVICE);
    fill_bkg_rect_attributes(0u,0u,20u,1u,5u);
    st_console_rule(2u,0u);
    gotoxy(5,3);printf("FLIGHT TIP");
    fill_bkg_rect_attributes(0u,3u,20u,1u,5u);
    gotoxy(4,5);printf(fuel?"3 manual fills":"3 hull repairs");
    gotoxy(4,6);printf(fuel?"AUTO FUEL":"AUTO REPAIR");
    gotoxy(1,7);printf("Enable on arrival?");
    gotoxy(1,8);printf("Keeps voyage cash");
    gotoxy(2,9);printf("and trade money.");
    gotoxy(0,10);printf("Normal costs apply.");
    gotoxy(7,11);printf("%c YES",yes?'>':' ');
    gotoxy(7,12);printf("%c NO",yes?' ':'>');
    fill_bkg_rect_attributes(0u,yes?11u:12u,20u,1u,7u);
    fill_bkg_rect_attributes(0u,yes?12u:11u,20u,1u,0u);
    gotoxy(1,14);printf("Change later in");
    gotoxy(1,15);printf("Flight Options.");
    gotoxy(3,16);printf("D-pad: Select");
    st_ui_action_footer(ST_CTL_CONFIRM,ST_CTL_NO,4u); /* 5..7 own the tip artwork and selection. */
    VBK_REG=VBK_TILES;
}
