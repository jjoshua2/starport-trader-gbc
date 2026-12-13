/* Original starport drydock. GPL-2.0-or-later. */
#pragma bank 10
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "ship_showcase.h"
#include "shipyard_ui.h"
#include "ui_colors.h"
#include "ui_font.h"

/* The two flanking gantries use the same five tiles. Keep all BG1 showroom patterns below the yard cache. */
static const uint8_t gantry[5][16]={
    {255,0, 129,126, 189,66, 189,90, 189,66, 129,126, 255,0, 66,0},
    {66,0, 126,0, 102,24, 102,24, 102,24, 102,24, 126,0, 66,0},
    {126,0, 66,60, 66,60, 66,60, 66,60, 66,60, 66,60, 126,0},
    {66,0, 102,0, 126,0, 60,66, 60,66, 126,0, 102,0, 66,0},
    {66,0, 102,0, 126,0, 255,0, 129,126, 189,66, 129,126, 255,0}
};
static const uint8_t rail[8]={97,98,99,100,100,99,98,101};
static const palette_color_t metal[4]={RGB(1,4,9),RGB(9,12,19),RGB(30,15,7),RGB(31,27,13)};
static const palette_color_t panel[4]={RGB(3,8,15),RGB(8,15,22),RGB(17,23,28),RGB(30,30,25)};
static const palette_color_t trade[4]={RGB(6,9,17),RGB(12,15,21),RGB(24,18,10),RGB(31,27,14)};

void st_showcase_frame(uint8_t hull,uint8_t page,uint8_t pests,uint8_t mode) ST_GAME_BANKED {
    static const char *const labels[]={"SHOWROOM","COMPARE SHIPS","CONFIRM TRADE"};
    const char *title=pests && !page?"TRIBBLE CUT":labels[page];
    uint8_t i;
    VBK_REG=VBK_TILES;
    if(mode!=ST_SHOWCASE_PANEL){
        if(hull<6u)st_showcase_art_0(hull);
        else st_showcase_art_1(hull);
    }
    if(mode==ST_SHOWCASE_ENTER){
        set_bkg_data(97u,5u,gantry[0]);
        for(i=0u;i<20u;i+=19u){
            set_bkg_tiles(i,2u,1u,8u,rail);
            fill_bkg_rect_attributes(i,2u,1u,8u,5u);
            VBK_REG=VBK_TILES;
        }
#ifdef ST_UI_FONT_PREVIEW
        st_ui_emphasis_load();
#endif
    }
    /* Keep the actual hangar on screen through the entire transaction. */
    fill_bkg_rect(0u,0u,20u,2u,0u);
    fill_bkg_rect(0u,10u,20u,8u,0u);
    fill_bkg_rect_attributes(0u,10u,20u,8u,0u);
    VBK_REG=VBK_TILES;
    st_ui_colors_begin(1u);
    set_bkg_palette(5u,1u,metal);
    if(page==ST_OFFER_CONFIRM)set_bkg_palette(1u,1u,trade);
    st_ui_color_row(0u,pests && !page?ST_UI_CAUTION:ST_UI_HEADING);
    st_ui_color_row(1u,ST_UI_INFO);
#ifdef ST_UI_FONT_PREVIEW
    st_ui_emphasize_text(0u,0u,title);
    st_ui_emphasize_text(0u,1u,st_shiptypes[hull].name);
#else
    gotoxy(0,0);printf("%s",title);
    gotoxy(0,1);printf("%s",st_shiptypes[hull].name);
#endif
    gotoxy(hull==9u?15u:16u,0u);printf("%u/10",(unsigned)(hull+1u));
    if(pests){
        gotoxy(12u,1u);printf("Base 25");putchar('%');
        fill_bkg_rect_attributes(12u,1u,8u,1u,ST_UI_CAUTION);
        VBK_REG=VBK_TILES;
    }
    if(page!=ST_OFFER_CONFIRM){
        set_bkg_palette(1u,1u,panel);
        /* A distinct heading and spaced columns on the same dark deck. */
        for(i=0u;i<20u;i+=7u)fill_bkg_rect_attributes(i,10u,6u,2u,ST_UI_HEADING);
        VBK_REG=VBK_TILES;
    }
}
