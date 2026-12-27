/* Shared graphical controls + trade panel art in a dedicated bank.
 * All patterns are page-local. No pointer into a caller's ROM bank.
 * GPL-2.0-or-later. */
#pragma bank 28 /* Main screen renderer now owns bank 31. Bank 28 has room for shared UI assets. */
#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>
#include "ui_controls.h"
#include "ui_colors.h"
#include "trade_panels.h"
#include "trade_panel_tiles.h"
#include "equipment_panel_tiles.h"
static const palette_color_t control_footer[4]={
    RGB(2,4,10),RGB(8,12,19),RGB(19,22,24),RGB(31,30,25)
};
static const char *const actions[ST_CTL_COUNT]={
    "","Buy","Sell","Dump","Jettison","Take","Cancel","Back","Select","Dismiss",
    "Hire","Confirm","No","Toggle","Trade","Accept","OK","Next","Close","Title","Done",
    "Warp","Jump","Leave","Exit","Market","Quantity","Map","Route","Service","Attack","Retreat","Stop",
    "Track","Untrack","Retire","Rankings","Install pod",
    "Insure","End policy","Compare","Change","Special","Retry","Discard","Manage","Reset",
    "Pass","Inspect","Bribe","Surrender","Pay","Salvage","Board","Give","Meet","Drink",
    "Fly","Mission","Port","Report","Quests","Buy 1","Sell 1","File","Sign","Abandon",
    "Install","Repair","End run","Flee","Skip","Bank"
};
static void load_caps(void){
    VBK_REG=VBK_TILES;
    set_bkg_data(ST_CTL_A_TILE,2u,control_cap_tiles);
}
void st_ui_load_caps(void) ST_GAME_BANKED {load_caps();}
void st_ui_load_caps_at(uint8_t first) ST_GAME_BANKED {
    VBK_REG=VBK_TILES;
    set_bkg_data(first,2u,control_cap_tiles);
}
void st_ui_action_footer(uint8_t a,uint8_t b,uint8_t slot) ST_GAME_BANKED {
    uint8_t row[20]={0},n=0u,i,x;
    const char *label;
    uint8_t preserve=slot&0x80u;
    slot&=0x7fu;
    if(a>=ST_CTL_COUNT || b>=ST_CTL_COUNT || slot>7u)return;
    if(a){
        row[0]=ST_CTL_A_TILE;n=2u;
        label=actions[a];
        while(*label && n<20u)row[n++]=(uint8_t)(*label++-' ');
    }
    if(b){
        label=actions[b];i=(uint8_t)strlen(label);x=(uint8_t)(18u-i);
        if(x<n)return;
        row[x]=ST_CTL_B_TILE;
        x+=2u;
        while(*label)row[x++]=(uint8_t)(*label++-' ');
    }
    load_caps();
    if(!preserve)set_bkg_palette(slot,1u,control_footer);
    set_bkg_tiles(0u,17u,20u,1u,row);
    fill_bkg_rect_attributes(0u,17u,20u,1u,slot);
    VBK_REG=VBK_TILES;
    if(slot || !preserve)st_ui_colors_claim();
}
/* Each portrait occupies 16 BG0 patterns (192..207); the rule is
 * 208, vertical divider 209. None overlaps the console, medium
 * font, or mini market icons. */
static const palette_color_t panel_inks[10][4]={
    {RGB(2,4,10),RGB(6,13,21),RGB(12,23,29),RGB(31,30,25)},
    {RGB(2,4,10),RGB(12,8,7),RGB(23,17,12),RGB(31,27,21)},
    {RGB(2,4,10),RGB(8,12,20),RGB(17,19,23),RGB(31,30,25)},
    {RGB(2,4,10),RGB(10,10,12),RGB(20,18,17),RGB(31,27,21)},
    {RGB(2,4,10),RGB(9,13,23),RGB(17,23,30),RGB(31,30,25)},
    {RGB(2,4,10),RGB(9,12,17),RGB(19,23,27),RGB(29,31,30)},
    {RGB(2,4,10),RGB(5,13,10),RGB(13,24,19),RGB(29,31,25)},
    {RGB(2,4,10),RGB(10,12,16),RGB(19,21,25),RGB(30,30,25)},
    {RGB(2,4,10),RGB(12,7,18),RGB(23,15,29),RGB(31,27,31)},
    {RGB(2,4,10),RGB(7,13,20),RGB(17,23,27),RGB(29,31,30)}
};
static const palette_color_t panel_rule_ink[4]={RGB(1,3,8),RGB(8,14,23),RGB(12,20,30),RGB(31,30,25)};
static const uint8_t panel_map[16]={192,193,194,195,196,197,198,199,200,201,202,203,204,205,206,207};
static const uint8_t panel_rule[16]={0,0,0,0,0,0,0,0,0,0,0,0,0,255,0,0};
static const uint8_t panel_divider[16]={
    0,16,0,16,0,16,0,16,0,16,0,16,0,16,0,16
};
/* Frontier owns BG1 0..59 for its panorama. Use the next 16 tiles
 * for the Classic commodity portrait in the terminal's blue palette. */
void st_front_good_art(uint8_t good) ST_GAME_BANKED {
    uint8_t i,tiles[16];
    for(i=0;i<16u;i++)tiles[i]=60u+i;
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(60u,16u,trade_panel_tiles[good]);
    fill_bkg_rect_attributes(16u,5u,4u,4u,8u);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(16u,5u,4u,4u,tiles);
}
void st_trade_panel_art(uint8_t good) ST_GAME_BANKED {
    if(good>=ST_GOODS)return;
    VBK_REG=VBK_TILES;
    set_bkg_data(192u,16u,trade_panel_tiles[good]);
    set_bkg_palette(3u,1u,panel_inks[good]);
    set_bkg_tiles(0u,5u,4u,4u,panel_map);
    fill_bkg_rect_attributes(0u,5u,4u,4u,3u);
    VBK_REG=VBK_TILES;
    set_bkg_data(208u,1u,panel_rule);
    set_bkg_data(ST_TRADE_PANEL_DIVIDER_TILE,1u,panel_divider);
    set_bkg_palette(2u,1u,panel_rule_ink);
    fill_bkg_rect(4u,5u,1u,4u,ST_TRADE_PANEL_DIVIDER_TILE);
    fill_bkg_rect_attributes(4u,5u,1u,4u,2u);
    VBK_REG=VBK_TILES;
    fill_bkg_rect(0u,2u,20u,1u,208u);
    fill_bkg_rect_attributes(0u,2u,20u,1u,2u);
    VBK_REG=VBK_TILES;
    st_ui_colors_claim();
}
void st_trade_panel_rule(uint8_t y) ST_GAME_BANKED {
    fill_bkg_rect(0u,y,20u,1u,208u);
    fill_bkg_rect_attributes(0u,y,20u,1u,2u);
    VBK_REG=VBK_TILES;
}

/* Equipment pages exclusively reserve BG0 192..207, palette 6,
 * cols 0..3 / rows 5..8. The shop text begins in col 5.
 * All Classic and NG+ catalog items (including rare fitted gear) plus empty and
 * unavailable slots have deterministic original 32x32 portraits. */
static const palette_color_t equipment_ink[4][4]={
    {RGB(1,4,9),RGB(7,13,19),RGB(17,22,26),RGB(31,30,25)},
    {RGB(1,4,9),RGB(5,14,21),RGB(10,23,29),RGB(25,31,31)},
    {RGB(1,4,9),RGB(7,13,10),RGB(14,24,17),RGB(29,31,25)},
    {RGB(1,4,9),RGB(8,12,17),RGB(17,20,23),RGB(25,27,27)}
};
void st_ui_equipment_panel(uint8_t cat,uint8_t item,uint8_t init) ST_GAME_BANKED {
    uint8_t index,palette=cat;
    if(item==255u || item==254u){index=item==255u?13u:14u;palette=3u;}
    else if(cat==0u && item<ST_WEAPONS)index=item;
    else if(cat==1u && item<ST_SHIELDS)index=4u+item;
#ifdef ST_ACHIEVEMENT_REVIEW
    else if(cat==2u && item>=F_SURVEY)index=item==F_SURVEY?9u:item==F_CRADLE?7u:8u;
    else if(cat==2u && item==ST_GADGET_SMUGGLER)index=15u;
#endif
    else if(cat==2u && item<ST_GADGETS)index=7u+item;
    else return;
    VBK_REG=VBK_TILES;
    set_bkg_data(192u,16u,equipment_panel_tiles[index]);
    set_bkg_palette(6u,1u,equipment_ink[palette]);
    if(init){
        set_bkg_tiles(0u,5u,4u,4u,panel_map);
        fill_bkg_rect_attributes(0u,5u,4u,4u,6u);
    }
    VBK_REG=VBK_TILES;
    st_ui_colors_claim();
}
