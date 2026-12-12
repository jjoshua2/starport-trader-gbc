/* Native console ornaments. GPL-2.0-or-later. */
#pragma bank 18
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "console_art.h"
#include "cinematic.h"
#include "ui_colors.h"
#include "ui_controls.h"
#include "registry_tiles.h"
#include "ui_font.h"
#include <string.h>

/* One title per page. Center in the 20-cell field and never change
 * the body font or touch BG1 scenery for a weight change. */
void st_console_heading(uint8_t row,uint8_t heading) ST_GAME_BANKED {
    static const char *const names[ST_HEAD_COUNT]={
        "CHOOSE CAPTAIN","COMMANDER NAME","START A NEW CAREER","SELECT CAREER SLOT",
        "CAREER RANKINGS","COMMANDER CAREER","CONFIRM RETIREMENT","COMMANDER STATS",
        "SHIP DETAILS","CONFIRM TRADE","MAINTENANCE BAY",
        "PERSONNEL ROSTER","COMBAT OPTIONS","PRICE COMPARISON","TRACK DESTINATION",
        "NEW COMMANDER"
    };
    const char *title;
    uint8_t x;
    if(heading>=ST_HEAD_COUNT)return;
    title=names[heading];
    x=(20u-(uint8_t)strlen(title))/2u;
#ifdef ST_UI_FONT_PREVIEW
    st_ui_load_uppercase();
    st_ui_emphasize_text(x,row,title);
#else
    gotoxy(x,row);printf("%s",title);
#endif
}

static const palette_color_t vista_ink[3][4]={
    {RGB(1,4,9),RGB(6,12,20),RGB(10,21,26),RGB(24,31,30)},
    {RGB(1,4,9),RGB(10,11,21),RGB(20,19,29),RGB(31,29,26)},
    {RGB(1,4,9),RGB(14,10,21),RGB(30,17,13),RGB(31,28,17)}
};

void st_registry_vista(uint8_t row) ST_GAME_BANKED {
    uint8_t i;
    set_bkg_palette(3u,2u,vista_ink[0]);
    set_bkg_palette(6u,1u,vista_ink[2]);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,80u,vista_tiles);
    for(i=0u;i<4u;i++)set_bkg_tiles(0u,row+i,20u,1u,vista_attributes);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,row,20u,4u,vista_map);
    st_cinematic_detail(ST_DETAIL_SKY);
}

void st_console_rule(uint8_t row,uint8_t palette) ST_GAME_BANKED {
    VBK_REG=VBK_TILES;
    set_bkg_data(97u,sizeof(wing_tiles)/16u,wing_tiles);
    set_bkg_tiles(0u,row,20u,1u,wing_map);
    fill_bkg_rect_attributes(0u,row,20u,1u,palette);
    VBK_REG=VBK_TILES;
}

void st_draw_replacement(uint8_t slot) ST_GAME_BANKED {
    static const palette_color_t paper[4]={RGB(1,4,9),RGB(8,14,20),RGB(19,23,25),RGB(31,29,22)};
    set_bkg_palette(0u,1u,paper);
    st_ui_colors_begin(1u);
    st_registry_vista(1u);
    st_console_heading(5u,ST_HEAD_REPLACE);
    st_ui_color_row(5u,ST_UI_HEADING);
    gotoxy(2,8);printf("Replace the saved");
    gotoxy(2,9);printf("career in slot %u?",(unsigned)slot);
    st_ui_color_row(9u,ST_UI_INFO);
    gotoxy(1,11);printf("Cannot be undone.");
    st_ui_color_row(11u,ST_UI_DANGER);
    st_console_rule(13u,2u);
    gotoxy(1,14);printf("Rankings are kept.");
    st_ui_action_footer(ST_CTL_CONFIRM,ST_CTL_CANCEL,7u);
}
