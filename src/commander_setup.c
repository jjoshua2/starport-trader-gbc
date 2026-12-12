/* Commander creation, original game skill allocation. GPL-2.0-or-later. */
#pragma bank 30
#include "ui_controls.h"
#include <gb/gb.h>
#include <string.h>
#include <gb/cgb.h>
#include "career_ui.h"
#include "console_art.h"
#include "ui_colors.h"
#include "commander_tiles.h"

static const char *const skill_names[5]={"PILOT","FIGHTER","TRADER","ENGINEER","LEVEL"};
static const char *const level_names[5]={"BEGINNER","EASY","NORMAL","HARD","IMPOSSIBLE"};
static const char *const skill_help[5]={
    "Dodge and escape","Laser hit chance","Better trade prices",
    "Damage and repairs","Sets game challenge"
};
#define NIGHT RGB(1,4,9)
#define PAPER RGB(31,30,25)
/* The visor, dial highlights and far skyline share the same blue ramp.
 * Keep the Classic amber-on-paper warning for an unfinished draft. */
static const palette_color_t inks[7][4]={
    {NIGHT,RGB(5,10,16),RGB(13,22,26),PAPER},
    {RGB(3,11,16),RGB(7,16,20),RGB(12,25,27),RGB(30,31,29)},
    {NIGHT,RGB(6,11,19),RGB(11,22,27),RGB(24,31,31)},
    {NIGHT,RGB(4,11,16),RGB(8,22,20),RGB(17,31,23)},
    {PAPER,RGB(30,24,12),RGB(23,14,1),RGB(15,8,0)},
    {NIGHT,RGB(11,10,21),RGB(26,13,17),RGB(31,26,16)},
    {NIGHT,RGB(13,10,13),RGB(26,16,9),RGB(31,28,18)}
};
/* Two independent half-cell segments. Five tiles show all ten steps. */
#define BAR 236u
static const uint8_t setup_glyphs[9*16]={
    0,0, 0,0, 0xee,0, 0xee,0,    0xee,0,    0xee,0, 0xee,0,    0,0,
    0,0, 0,0, 0xee,0xe0, 0x0e,0xe0, 0x0e,0xe0, 0x0e,0xe0, 0xee,0,    0,0,
    0,0, 0,0, 0xee,0xee, 0,0xee,   0,0xee,   0,0xee,   0xee,0,    0,0,
    /* Direction legends. */
    0,0, 0,0, 0,0x28, 0,0x44, 0,0xfe, 0,0x44, 0,0x28, 0,0,
    0,0, 0,0x10, 0,0x38, 0,0x54, 0,0x10, 0,0x54, 0,0x38, 0,0x10,
    /* Pilot wings, targeting reticle, trading crate and wrench. */
    0,0, 0x10,0x10, 0x10,0x10, 0x38,0xfe, 0x10,0x7c, 0x38,0x10, 0x28,0, 0,0,
    0,0x10, 0x38,0x28, 0x44,0x44, 0x10,0xd6, 0x44,0x44, 0x38,0x28, 0,0x10, 0,0,
    0x38,0x38, 0x7c,0x44, 0x92,0xee, 0x10,0xfe, 0x10,0xfe, 0x92,0xee, 0xfe,0xfe, 0,0,
    0,0x08, 0x10,0x12, 0x10,0x1e, 0x08,0x1c, 0x10,0x30, 0x20,0x60, 0xc0,0x40, 0,0
};

static uint8_t append(uint8_t *row,uint8_t x,const char *s){
    while(x<20u && *s)row[x++]=(uint8_t)(*s++-' ');
    return x;
}
static void text(uint8_t y,const char *s,uint8_t ink){
    uint8_t row[20]={0},len=0u;
    while(len<20u && s[len])len++;
    append(row,(20u-len)>>1u,s);
    set_bkg_tiles(0u,y,20u,1u,row);
    fill_bkg_rect_attributes(0u,y,20u,1u,ink);
    VBK_REG=VBK_TILES;
}
static void setup_summary(uint8_t remaining){
    if(remaining){
        char message[21]="Spend ";
        uint8_t x=6u;
        if(remaining>=10u)message[x++]='1';
        message[x++]=(char)('0'+remaining%10u);
        strcpy(message+x,remaining==1u?" more point":" more points");
        text(13u,message,ST_UI_CAUTION);
    }else text(13u,"20/20 points ready",ST_UI_GOOD);
    text(15u,remaining?"Select: Name":"SEL: Name Start: OK",0u);
    st_ui_action_footer(remaining?ST_CTL_NONE:ST_CTL_CONFIRM,ST_CTL_BACK,7u);
}
static void setup_label(const uint8_t skills[4],uint8_t difficulty,uint8_t index,uint8_t selected){
    uint8_t row[20]={0},i,v,y=8u+index;
    if(index==selected)row[0]='>'-' ';
    if(index<4u)row[1]=BAR+5u+index;
    append(row,2u,skill_names[index]);
    if(index<4u){
        v=skills[index];
        if(v==10u)row[10]='1'-' ';
        row[11]=(uint8_t)('0'-' '+v%10u);
        for(i=13u;i<18u;i++){
            row[i]=BAR+(v>1u?2u:v);
            v=v>1u?v-2u:0u;
        }
    }else append(row,9u,level_names[difficulty]);
    set_bkg_tiles(0u,y,20u,1u,row);
    fill_bkg_rect_attributes(0u,y,20u,1u,index==selected?ST_UI_HEADING:0u);
    VBK_REG=VBK_TILES;
}
void st_draw_setup(const uint8_t skills[4],uint8_t difficulty,uint8_t selected,uint8_t remaining,const char *name) __banked {
    uint8_t i;
    st_ui_colors_claim();
    set_bkg_palette(0u,7u,inks[0]);
    set_bkg_data(BAR,9u,setup_glyphs);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,sizeof(deck_tiles)/16u,deck_tiles);
    set_bkg_tiles(0u,1u,20u,6u,deck_attrs);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,1u,20u,6u,deck_map);
    st_console_heading(0u,ST_HEAD_SETUP);
    st_ui_color_row(0u,ST_UI_HEADING);
    text(7u,name[0]?name:"AUTO NAME",6u);
    for(i=0u;i<5u;i++)setup_label(skills,difficulty,i,selected);
    setup_summary(remaining);
    text(14u,skill_help[selected],ST_UI_INFO);
    text(16u,"  Change    Select",ST_UI_INFO);
    set_bkg_tile_xy(1u,16u,BAR+3u);
    set_bkg_tile_xy(11u,16u,BAR+4u);
}
void st_update_setup(const uint8_t skills[4],uint8_t difficulty,uint8_t previous,
                     uint8_t selected,uint8_t remaining,uint8_t old_remaining) __banked {
    if(previous!=selected){
        setup_label(skills,difficulty,previous,selected);
        text(14u,skill_help[selected],ST_UI_INFO);
    }
    setup_label(skills,difficulty,selected,selected);
    if(remaining!=old_remaining)setup_summary(remaining);
}
