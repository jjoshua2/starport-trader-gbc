/* Commander creation, original game skill allocation. GPL-2.0-or-later.
 * Keep setup data/art in an independent switchable ROM bank; bank 9
 * contains the dossier, rankings, equipment and career result screens. */
#pragma bank 30
#ifdef ST_ACHIEVEMENT_REVIEW
/* The expanded editor has a sixth rule row, variable budget and guide. */
#include "ui_controls.h"
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "career_ui.h"
#include "ui_colors.h"
#include "main_screen.h"
#include "achievement_skin.h"
#include "achievement_live.h"
#include "scenario_rules.h"
#include <string.h>
void st_refresh_setup_limits(void) ST_MAIN_BANKED {
    uint8_t i,total=0u;
    st_main_setup_budget=st_ach_live_setup_options(&st_main_setup_max_difficulty,&st_main_setup_choices);
    if(!(st_main_setup_choices&(1u<<st_main_setup_choice)))st_main_setup_choice=0u;
    if(st_main_setup_choices==1u && st_main_setup_selection==5u)st_main_setup_selection=4u;
    if(st_main_setup_difficulty>st_main_setup_max_difficulty)st_main_setup_difficulty=st_main_setup_max_difficulty;
    for(i=0u;i<4u;i++)total+=st_main_setup_skills[i];
    if(total>st_main_setup_budget)memset(st_main_setup_skills,5,sizeof(st_main_setup_skills));
}
uint8_t st_setup_valid(void) ST_MAIN_BANKED {
    uint8_t i,total=0u;
    for(i=0u;i<4u;i++)total+=st_main_setup_skills[i];
    return total>=20u && total<=st_main_setup_budget && st_main_setup_difficulty<=st_main_setup_max_difficulty;
}
/* Keep the sixth row and fixed levels in the editor bank. Changing
 * a rule can change both rows, so request a full redraw in that case. */
uint8_t st_edit_setup(uint8_t key,uint8_t previous) ST_MAIN_BANKED {
    if(st_main_setup_choices!=1u){
        /* Preserve the quick UP-from-Pilot route to Level. Rules is
         * inserted between Engineer and Level, not after Level. */
        if(key & J_UP)st_main_setup_selection=previous==4u?5u:previous==5u?3u:previous?previous-1u:4u;
        if(key & J_DOWN)st_main_setup_selection=previous==3u?5u:previous==5u?4u:previous==4u?0u:previous+1u;
    }else{
        if(key & J_UP)st_main_setup_selection=st_main_setup_selection?st_main_setup_selection-1u:4u;
        if(key & J_DOWN)st_main_setup_selection=(uint8_t)((st_main_setup_selection+1u)%5u);
    }
    if(st_main_setup_selection<4u){
        if((key & J_LEFT) && st_main_setup_skills[st_main_setup_selection]>1u)st_main_setup_skills[st_main_setup_selection]--;
        if((key & J_RIGHT) && st_main_setup_skills[st_main_setup_selection]<10u &&
            st_main_setup_points_remaining()>0u)st_main_setup_skills[st_main_setup_selection]++;
    }else{
        if(st_main_setup_selection==5u && (key & (J_LEFT|J_RIGHT))){
            st_main_setup_choice=st_ach_setup_next(st_main_setup_choices,st_main_setup_choice,(uint8_t)(key & J_RIGHT));
            return 1u;
        }
        if(st_main_setup_choice!=ST_SETUP_HARD_PLUS && st_main_setup_choice!=ST_SETUP_IMP_PLUS && st_main_setup_selection==4u){
            if((key & J_LEFT) && st_main_setup_difficulty>0u)st_main_setup_difficulty--;
            if((key & J_RIGHT) && st_main_setup_difficulty<st_main_setup_max_difficulty)st_main_setup_difficulty++;
        }
    }
    return 0u;
}
#define CAREER_PAPER RGB(31,30,25)
static const char *const skill_names[5]={"PILOT","FIGHTER","TRADER","ENGINEER","LEVEL"};
static const char *const level_names[5]={"BEGINNER","EASY","NORMAL","HARD","IMPOSSIBLE"};
/* Actual original rule effects, not recommendations or promised odds. */
static const char *const skill_help[5]={
    "Dodge and escape","Laser hit chance","Better trade prices",
    "Damage and repairs","Sets game challenge"
};
/* Native 8x8 instrument segments; tiles 236/237 are page-local, outside
 * the console font (other pages, including news, reload their own art). */
#define SKILL_SEGMENT_TILE 236u
static const uint8_t skill_segments[32]={
    0,0,0,0,0,0x7e,0,0x42,0,0x42,0,0x7e,0,0,0,0,
    0,0,0,0,0x7e,0x7e,0x7e,0x42,0x42,0x7e,0x7e,0x7e,0,0,0,0
};
static const palette_color_t skill_ink[4]={
    CAREER_PAPER,RGB(15,29,26),RGB(4,16,17),RGB(2,7,12)
};
static void skill_gauge(uint8_t row,uint8_t value){
    if(value>10u)value=10u;
    if(value)fill_bkg_rect(1u,row,value,1u,SKILL_SEGMENT_TILE+1u);
    if(value<10u)fill_bkg_rect((uint8_t)(1u+value),row,(uint8_t)(10u-value),1u,SKILL_SEGMENT_TILE);
    fill_bkg_rect_attributes(1u,row,10u,1u,6u);
    VBK_REG=VBK_TILES;
}

/* Direct ASCII-to-tile rows preserve the full 20 columns without
 * advancing the console cursor. printf on row 17 with a 20th character
 * scrolls the text and native instrument tiles up by one row. */
static void setup_text_row(uint8_t y,const char *s){
    uint8_t tiles[20],i=0u;
    while(i<20u && *s)tiles[i++]=(uint8_t)(*s++-' ');
    while(i<20u)tiles[i++]=0u;
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,y,20u,1u,tiles);
}
/* Same native 8x8 caps, dark ink, spacing, and BG0 95/96 reservation
 * as the shared action footer in PR #393. This text-only page owns
 * palette 7 and the two tiles; its skill gauges use palette 6. */
void st_draw_setup_action_footer(uint8_t prompt) __banked {
    static const palette_color_t footer_ink[4]={RGB(2,4,10),RGB(8,12,19),RGB(19,22,24),RGB(31,30,25)};
    static const char *const left[]={"","Review","Confirm","Continue","Next"};
    uint8_t row[20]={0},caps[32],n=2u,x;
    const char *label,*right;
    if(prompt>ST_SETUP_FOOTER_GUIDE)return;
    right=prompt==ST_SETUP_FOOTER_UNUSED?"Edit":"Back";
    label=left[prompt];
    if(*label){row[0]=95u;while(*label)row[n++]=(uint8_t)(*label++-' ');}
    x=(uint8_t)(18u-strlen(right));row[x]=96u;x+=2u;
    while(*right)row[x++]=(uint8_t)(*right++-' ');
    st_ach_skin_tile(ACH_A,0u,caps);st_ach_skin_tile(ACH_B,0u,caps+16u);
    VBK_REG=VBK_TILES;set_bkg_data(95u,2u,caps);
    set_bkg_palette(7u,1u,footer_ink);
    set_bkg_tiles(0u,17u,20u,1u,row);
    fill_bkg_rect_attributes(0u,17u,20u,1u,7u);
    VBK_REG=VBK_TILES;st_ui_colors_claim();
}
static const char *const rule_names[ST_SETUP_CHOICE_COUNT]={
    "Classic","Hard+","Impossible+","Warzone","Trade Embargo","Police State","Wormhole Net"
};
static void setup_summary(uint8_t remaining){
    fill_bkg_rect(0u,3u,20u,2u,0u);
    if(st_main_setup_budget>20u){
        uint8_t valid=remaining<=st_main_setup_budget-20u;
        gotoxy(0u,3u);printf("Used: %u/%u",(unsigned)(st_main_setup_budget-remaining),(unsigned)st_main_setup_budget);
        st_ui_color_row(3u,valid?ST_UI_GOOD:ST_UI_CAUTION);
        setup_text_row(4u,valid?(remaining?"Bonus pts optional":"All points assigned"):"Assign at least 20");
        st_ui_color_row(4u,valid?ST_UI_INFO:ST_UI_CAUTION);
        if(st_main_setup_choices==1u)setup_text_row(15u,valid?"SEL: Name Start: OK":"SELECT: PICK NAME");
        st_draw_setup_action_footer(!valid?ST_SETUP_FOOTER_BLOCKED:(remaining||st_main_setup_choice)?ST_SETUP_FOOTER_REVIEW:ST_SETUP_FOOTER_CONFIRM);
        return;
    }
    gotoxy(0u,3u);printf("Left: %u",(unsigned)remaining);
    st_ui_color_row(3u,remaining?ST_UI_CAUTION:ST_UI_GOOD);
    gotoxy(0u,4u);printf("%s",remaining?"Spend remaining pts":"All points assigned");
    st_ui_color_row(4u,remaining?ST_UI_CAUTION:ST_UI_INFO);
    setup_text_row(15u,remaining?"SELECT: PICK NAME":"SEL: Name Start: OK");
    st_draw_setup_action_footer(remaining?ST_SETUP_FOOTER_BLOCKED:ST_SETUP_FOOTER_CONFIRM);
}
static void setup_help(uint8_t selected){
    if(st_main_setup_choices!=1u){
        setup_text_row(16u,selected==4u?"SELECT: Level guide":"UD/LR  Select: Name");
        setup_text_row(15u,selected==5u?"Review before start":
            selected==4u && (st_main_setup_choice==ST_SETUP_HARD_PLUS || st_main_setup_choice==ST_SETUP_IMP_PLUS)?
            "Fixed by challenge":skill_help[selected]);
        st_ui_color_row(15u,ST_UI_INFO);return;
    }
    fill_bkg_rect(0u,14u,20u,1u,0u);
    gotoxy(0u,14u);
    setup_text_row(15u,selected==4u?"SELECT: Level guide":
        st_main_setup_points_remaining()?"SELECT: PICK NAME":"SEL: Name Start: OK");
    if(selected==4u && st_main_setup_max_difficulty==3u)printf("Moon unlocks IMP.");
    else
    printf("%s",skill_help[selected]);
    st_ui_color_row(14u,ST_UI_INFO);
}
static void setup_label(const uint8_t skills[4],uint8_t difficulty,uint8_t row,uint8_t selected){
    uint8_t y=(uint8_t)(5u+row*2u);
    if(row==5u)y=13u;
    else if(row==4u && st_main_setup_choices!=1u)y=14u;
    fill_bkg_rect(0u,y,20u,1u,0u);
    gotoxy(0u,y);
    if(row==5u)printf("%cRULE: %s",row==selected?'>':' ',rule_names[st_main_setup_choice]);
    else
    {
        printf("%c%s: ",row==selected?'>':' ',skill_names[row]);
        if(row<4u)printf("%u",(unsigned)skills[row]);
        else{
            difficulty=st_ach_setup_level(st_main_setup_choice,difficulty);
            printf("%s",level_names[difficulty]);
        }
    }
    fill_bkg_rect_attributes(0u,y,20u,1u,row==selected?ST_UI_HEADING:0u);
    VBK_REG=VBK_TILES;
}
void st_draw_setup(const uint8_t skills[4],uint8_t difficulty,uint8_t selected,uint8_t remaining,const char *name) __banked {
    uint8_t i;
    st_ui_colors_begin(0u);
    set_bkg_palette(6u,1u,skill_ink);
    set_bkg_data(SKILL_SEGMENT_TILE,2u,skill_segments);
    gotoxy(0u,0u);printf("NEW COMMANDER");
    st_ui_color_row(0u,ST_UI_HEADING);
    setup_text_row(1u,name[0]?name:"AUTO NAME");
    gotoxy(0u,2u);
    if(st_main_setup_budget>20u)printf("NG+ %u points max",(unsigned)st_main_setup_budget);
    else
    printf("Allocate 20 points");
    for(i=0u;i<5u;i++){
        setup_label(skills,difficulty,i,selected);
        if(i<4u)skill_gauge(6u+i*2u,skills[i]);
    }
    if(st_main_setup_choices!=1u)setup_label(skills,difficulty,5u,selected);
    setup_summary(remaining);
    setup_help(selected);
    if(st_main_setup_choices==1u)
    setup_text_row(16u,"LR CHANGE  UD SELECT");
}
/* Only selection or allocation changes; no console reset, asset load,
 * audio reset, extra persistent state or palette rewrite. */
void st_update_setup(const uint8_t skills[4],uint8_t difficulty,uint8_t previous,
                     uint8_t selected,uint8_t remaining,uint8_t old_remaining) __banked {
    if(previous!=selected){
        setup_label(skills,difficulty,previous,selected);
        setup_help(selected);
    }
    setup_label(skills,difficulty,selected,selected);
    if(selected<4u && remaining!=old_remaining)skill_gauge(6u+selected*2u,skills[selected]);
    if(remaining!=old_remaining)setup_summary(remaining);
}

#else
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

#endif
