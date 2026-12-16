/* Native console ornaments. GPL-2.0-or-later. */
#pragma bank 18
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "console_art.h"
#include "sram_gb.h"
#include "cinematic.h"
#include "menu_motion.h"
#include "main_screen.h"
#include "campaign.h"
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
        "NEW COMMANDER","SPACE ENCOUNTER",
        "CAPTAIN SETTINGS","FLIGHT CONTROLS","CREDITS & LICENSE",
        "CAREER COMPLETE","SHIP DESTROYED","CAREER MENU"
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

void st_console_result_rule(void) ST_GAME_BANKED {
    uint8_t result=st_sram_result_best();
    st_console_rule(15u,0u);
    st_record_mark(result);
    if(result==ST_BEST_FIRST){gotoxy(3u,15u);printf(" FIRST SCORE  ");}
    else if(result==ST_BEST_NEW){gotoxy(2u,15u);printf(" NEW BEST SCORE ");}
    else if(result==ST_BEST_TIED){gotoxy(1u,15u);printf("  TIED BEST SCORE ");}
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

/* A two-object overlay for illustrated menus. The patterns live in OBJ
 * bank 1 below tile 128, separate from the signed BG pattern range.
 * Never animate text, meters, a pending choice or an undisclosed result. */
static const palette_color_t accent_ink[4]={
    RGB(2,4,10),RGB(1,4,9),RGB(12,23,29),RGB(31,30,23)
};
static const uint8_t accents[][16]={
    {0,0,0,0,0,0,0,0x10,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0x10,0x10,0x38,0,0x10,0,0,0,0,0,0},
    {0,0x10,0,0x10,0x10,0x10,0x38,0xfe,0x10,0x10,0,0x10,0,0x10,0,0},
    {0,0,0,0,0,0,0x30,0x7e,0,0,0,0,0,0,0,0},
    /* Closed eyelid masks just the two amber columns of the teller. */
    {0xc0,0,0xc0,0,0xc0,0,0,0,0xc0,0,0xc0,0,0,0,0,0},
    /* A two-cell courier and its lit drive. */
    {0,0,0,0,0x0c,0x0c,0x07,0x0f,0x78,0x7f,0x06,0x07,0x0c,0,0,0},
    {0,0,0,0,0,0,0xc0,0xe0,0,0xfe,0xf8,0,0,0,0,0},
    /* A short amber arc and two falling sparks. */
    {0,0,0x10,0x10,0x54,0x10,0x38,0x7c,0x10,0x38,0x28,0,0,0,0,0},
    {0,0,0x10,0,0,0,0,0,0x04,0,0,0,0x20,0x20,0,0},
    /* Lower the lid one pixel. Lit cheek on the left, shadow on the right. */
    {0xe0,0xe0,0xe0,0},
    {0,0xe0,0xe0,0},
    {0,0xc0,0xc0,0},
    /* Badge / running lamp. */
    {0,0x60,0,0x60},
    {0x60,0x60,0x60,0x60},
    /* Outbound relay wavefront, narrow then wide. */
    {0,0,0,0,0,0x20,0,0x10,0,0x10,0,0x20},
    {0,0,0,0x40,0,0x20,0,0x10,0,0x10,0,0x20,0,0x40}
};
static void glint(uint8_t id,uint8_t x,uint8_t y,uint8_t tile){
    set_sprite_tile(id,tile);
    set_sprite_prop(id,S_BANK|7u);
    move_sprite(id,x+8u,y+16u);
}
/* Authored focal points in the illuminated part of each quest panel.
 * Use only the displayed event ID, never reward or success information. */
static void quest_light(uint8_t event,uint8_t step,uint8_t tile){
    static const uint8_t anchor[][2]={
        {0,0},{44,31},{104,20},{78,40},{80,37},{73,51},
        {77,58},{89,32},{76,38},{37,35},{123,31},{33,36},
        {56,23},{74,27},{79,26},{78,26},{115,34},{114,34},
        {115,34},{76,44},{47,44},{80,32},{68,58},{45,72},
        {65,43},{29,41},{39,27},{27,45},{29,46},{22,53},
        {78,46},{57,30},{39,39},{120,38},{73,39},{74,39},{72,36}
    };
    if(!event || event>=sizeof(anchor)/sizeof(anchor[0]))return;
    uint8_t x=anchor[event][0],y=anchor[event][1];
    if(event==ST_EVENT_REACTOR_PICKUP || event==ST_EVENT_REACTOR_DELIVER){
        glint(1u,x-9u+step*4u,y+8u,3u);
    }else if(event==ST_EVENT_DRAGONFLY_OFFER || event==ST_EVENT_DRAGONFLY_CLUE){
        x-=step*2u;tile=3u;
    }else if(event==ST_EVENT_WILD_PICKUP || event==ST_EVENT_WILD_DELIVERY ||
             event==ST_EVENT_JAREK_PICKUP || event==ST_EVENT_ARTIFACT_DELIVERY){
        x+=step*2u;y-=step;
    }else if(event==ST_EVENT_TRIBBLE_SELL)y-=tile;
    glint(0u,x,y,tile);
}
/* The goggle and monocle variants use the same badge as helmeted crew.
 * These coordinates follow the six portrait silhouettes and identity art. */
static void crew_detail(uint8_t id,uint8_t tick){
    uint8_t type=(id-1u)%6u;
    if((type==1u && id!=8u && id!=26u) || (type==3u && id!=22u)){
        if(tick>=8u){HIDE_SPRITES;return;}
        if(type==1u){glint(0u,15u,56u,9u);glint(1u,23u,56u,10u);}
        else{glint(0u,17u,57u,9u);glint(1u,23u,57u,11u);}
    }else{
        /* A soft indicator traverses the uniform, clear of facial features. */
        if(tick>=32u){HIDE_SPRITES;return;}
        glint(0u,26u+(tick>>3u),72u,tick<8u || tick>=24u?12u:13u);
    }
    SHOW_SPRITES;
}

/* One running light on each hull, beside its engine or canopy. */
static void showroom_detail(uint8_t hull,uint8_t tick){
    static const uint8_t lamps[][2]={
        {38,47},{40,48},{48,48},{40,48},{29,48},
        {27,48},{37,48},{55,48},{28,48},{31,48}
    };
    if(tick<32u){
        uint8_t offset=tick*2u;
        glint(0u,76u-offset,17u,3u);
        glint(1u,76u+offset,17u,3u);
    }else{
        hide_sprite(1u);
        if(hull>=sizeof(lamps)/sizeof(lamps[0]))return;
        glint(0u,lamps[hull][0],lamps[hull][1],tick<38u || tick>=50u?12u:13u);
    }
    SHOW_SPRITES;
}
void st_draw_menu_detail(uint8_t scene,uint8_t frame,uint8_t phase) __banked {
    uint8_t i;
    if(phase==80u || (frame==4u && (scene==ST_DETAIL_PILOT || scene==ST_DETAIL_SKY))){
        for(i=0u;i!=40u;i++)hide_sprite(i);
        SPRITES_8x8;
        VBK_REG=VBK_ATTRIBUTES;
        set_sprite_data(0u,sizeof(accents)/16u,accents[0]);
        VBK_REG=VBK_TILES;
        if(scene!=ST_DETAIL_CREW)set_sprite_palette(7u,1u,accent_ink);
    }
    if(scene==ST_DETAIL_CREW){crew_detail(frame,phase-80u);return;}
    if(scene==ST_DETAIL_SHOWROOM){showroom_detail(frame,phase-80u);return;}
    if(scene==ST_DETAIL_TRAFFIC || scene==ST_DETAIL_COURIER){
        /* Enter at the left edge and sail fully off the right. */
        uint8_t y=scene==ST_DETAIL_COURIER?18u:32u;
        i=(phase-80u)*2u;
        glint(0u,i-16u,y-(i>>5u),5u);
        glint(1u,i-8u,y-(i>>5u),6u);
        SHOW_SPRITES;
        return;
    }
    i=(phase-80u)>>2u;
    if(i>2u)i=4u-i;
    switch(scene){
#ifdef ST_ACHIEVEMENT_REVIEW
    case ST_DETAIL_RELAY:
        /* Beacon and moving reflected light, inside the three-row strip. */
        glint(0u,22u,11u,i);
        glint(1u,30u+(phase-80u),11u,i?15u:14u);
        break;
#endif
    case ST_DETAIL_HARBOR:
        glint(0u,137u,24u,i);glint(1u,91u,69u,i);
        break;
    case ST_DETAIL_DEBRIS:
        glint(0u,75u,34u,i);glint(1u,116u,68u,i);
        break;
    case ST_DETAIL_PILOT:
        if(frame&128u)glint(0u,6u,18u,i);
        else glint(0u,102u+(phase-80u)/2u,27u-(phase-80u)/4u,i);
        break;
    case ST_DETAIL_SKY:
        glint(0u,(frame&128u)?20u:113u,(frame&128u)?18u:17u,i);
        break;
    case ST_DETAIL_VAULT:
        /* Alternate between the two stacks of bullion in the strip. */
        glint(0u,(frame&128u)?132u:16u,14u,i);
        break;
    case ST_DETAIL_SOLD:
        /* The price list has two empty cells before Cr. The profit
         * terminal has a track in the header instead. */
#ifndef ST_MARKET_TERMINAL_PREVIEW
        if(!st_main_market_profit)glint(0u,32u+(phase-80u)/2u,16u,i);
        else
#endif
            glint(0u,72u+(phase-80u)*2u,0u,i);
        break;
    case ST_DETAIL_TELLER:
        if(frame&128u){
            if(phase!=88u){HIDE_SPRITES;return;}
            glint(0u,75u,28u,4u);glint(1u,83u,28u,4u);
        }else{
            glint(0u,17u,18u,i);
            glint(1u,132u,36u-(phase-80u)/2u,3u);
        }
        break;
    case ST_DETAIL_BAY:
        if(frame&128u)glint(0u,109u,31u,i);
        else{
            glint(0u,116u,71u,i==2u?7u:i);
            glint(1u,115u+(phase-80u)/4u,74u+(phase-80u)/2u,8u);
        }
        break;
    case ST_DETAIL_CREST:
        glint(0u,(frame&128u)?89u:70u,(frame&128u)?10u:3u,i);
        break;
    default:
        quest_light(scene-ST_DETAIL_QUEST,(phase-80u)>>2u,i);
        break;
    }
    SHOW_SPRITES;
}
