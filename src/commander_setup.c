/* Commander creation, original game skill allocation. GPL-2.0-or-later.
 * Keep setup data/art in an independent switchable ROM bank; bank 9
 * contains the dossier, rankings, equipment and career result screens. */
#pragma bank 30
#include "ui_controls.h"
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "career_ui.h"
#include "ui_colors.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "main_screen.h"
#include "achievement_skin.h"
#include "achievement_live.h"
#include "scenario_rules.h"
#include <string.h>
#endif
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
#ifdef ST_ACHIEVEMENT_REVIEW
/* Same native 8x8 caps, dark ink, spacing, and BG0 95/96 reservation
 * as the shared action footer in PR #393. This text-only page owns
 * palette 7 and the two tiles; its skill gauges use palette 6. */
void st_draw_setup_action_footer(uint8_t prompt) __banked {
    static const palette_color_t footer_ink[4]={RGB(2,4,10),RGB(8,12,19),RGB(19,22,24),RGB(31,30,25)};
    static const char *const left[]={"","Review","Confirm","Continue"};
    uint8_t row[20]={0},caps[32],n=2u,x;
    const char *label,*right;
    if(prompt>ST_SETUP_FOOTER_UNUSED)return;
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
/* A native console briefing: specific public rule effects, never a
 * hidden price, encounter result, or promised balance estimate. */
void st_draw_challenge_brief(void) __banked {
    static const palette_color_t ink[]={RGB(1,4,9),RGB(5,14,21),RGB(13,23,29),CAREER_PAPER};
    uint8_t choice=st_main_setup_choice,rule=st_main_setup_scenario;
    if(choice==ST_SETUP_IMP_PLUS)rule=ST_RULE_IMPOSSIBLE_PLUS;
    set_bkg_palette(0u,1u,ink);st_ui_colors_begin(1u);
    setup_text_row(0u,"CHALLENGE BRIEF");st_ui_color_row(0u,ST_UI_HEADING);
    setup_text_row(2u,choice==ST_SETUP_HARD_PLUS?"Hard+ / Discovery":rule_names[choice]);
    st_ui_color_row(2u,ST_UI_CAUTION);
    gotoxy(0u,4u);printf("Level: %s",level_names[st_ach_setup_level(choice,st_main_setup_difficulty)]);
    if(rule==ST_RULE_WARZONE){
        setup_text_row(6u,"WARZONE");
        setup_text_row(8u,"More pirates in");setup_text_row(9u,"dangerous systems.");
        setup_text_row(10u,"Stronger pirate");setup_text_row(11u,"ships and gear.");
    }else if(rule==ST_RULE_EMBARGO){
        setup_text_row(6u,"TRADE EMBARGO");
        setup_text_row(8u,"West: no robot");setup_text_row(9u,"exports from ports.");
        setup_text_row(10u,"East: no machine");setup_text_row(11u,"exports from ports.");
    }else if(rule==ST_RULE_POLICE){
        setup_text_row(6u,"POLICE STATE");
        setup_text_row(8u,"Fewer pirates.");setup_text_row(9u,"More patrols where");
        setup_text_row(10u,"police exist; more");setup_text_row(11u,"cargo inspections.");
    }else if(rule==ST_RULE_NETWORK){
        setup_text_row(6u,"WORMHOLE NETWORK");
        setup_text_row(8u,"All six wormholes");setup_text_row(9u,"work both ways.");
        setup_text_row(10u,"Normal fuel tax");setup_text_row(11u,"and encounters.");
    }else{
        setup_text_row(6u,"IMPOSSIBLE+");
        setup_text_row(8u,"Tougher foes; more");setup_text_row(9u,"danger-zone pirates.");
        setup_text_row(10u,"West: no robot sales");setup_text_row(11u,"East: no machines");
        setup_text_row(12u,"from ports.");
    }
    st_ui_color_row(6u,ST_UI_INFO);
    setup_text_row(14u,"Rules last all run.");setup_text_row(15u,"Separate rankings.");
    st_draw_setup_action_footer(ST_SETUP_FOOTER_UNUSED);
}
#endif
static void setup_summary(uint8_t remaining){
    fill_bkg_rect(0u,3u,20u,2u,0u);
#ifdef ST_ACHIEVEMENT_REVIEW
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
#endif
    gotoxy(0u,3u);printf("Left: %u",(unsigned)remaining);
    st_ui_color_row(3u,remaining?ST_UI_CAUTION:ST_UI_GOOD);
    gotoxy(0u,4u);printf("%s",remaining?"Spend remaining pts":"All points assigned");
    st_ui_color_row(4u,remaining?ST_UI_CAUTION:ST_UI_INFO);
#ifdef ST_ACHIEVEMENT_REVIEW
    setup_text_row(15u,remaining?"SELECT: PICK NAME":"SEL: Name Start: OK");
    st_draw_setup_action_footer(remaining?ST_SETUP_FOOTER_BLOCKED:ST_SETUP_FOOTER_CONFIRM);
#else
    setup_text_row(15u,remaining?"Select: Name":"SEL: Name Start: OK");
    st_ui_action_footer(remaining?ST_CTL_NONE:ST_CTL_CONFIRM,ST_CTL_BACK,7u);
#endif
}
static void setup_help(uint8_t selected){
#ifdef ST_ACHIEVEMENT_REVIEW
    if(st_main_setup_choices!=1u){
        setup_text_row(15u,selected==5u?"Review before start":
            selected==4u && (st_main_setup_choice==ST_SETUP_HARD_PLUS || st_main_setup_choice==ST_SETUP_IMP_PLUS)?
            "Fixed by challenge":skill_help[selected]);
        st_ui_color_row(15u,ST_UI_INFO);return;
    }
#endif
    fill_bkg_rect(0u,14u,20u,1u,0u);
    gotoxy(0u,14u);
#ifdef ST_ACHIEVEMENT_REVIEW
    if(selected==4u && st_main_setup_max_difficulty==3u)printf("Moon unlocks IMP.");
    else
#endif
    printf("%s",skill_help[selected]);
    st_ui_color_row(14u,ST_UI_INFO);
}
static void setup_label(const uint8_t skills[4],uint8_t difficulty,uint8_t row,uint8_t selected){
    uint8_t y=(uint8_t)(5u+row*2u);
#ifdef ST_ACHIEVEMENT_REVIEW
    if(row==5u)y=13u;
    else if(row==4u && st_main_setup_choices!=1u)y=14u;
#endif
    fill_bkg_rect(0u,y,20u,1u,0u);
    gotoxy(0u,y);
#ifdef ST_ACHIEVEMENT_REVIEW
    if(row==5u)printf("%cRULE: %s",row==selected?'>':' ',rule_names[st_main_setup_choice]);
    else
#endif
    {
        printf("%c%s: ",row==selected?'>':' ',skill_names[row]);
        if(row<4u)printf("%u",(unsigned)skills[row]);
        else{
#ifdef ST_ACHIEVEMENT_REVIEW
            difficulty=st_ach_setup_level(st_main_setup_choice,difficulty);
#endif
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
#ifdef ST_ACHIEVEMENT_REVIEW
    if(st_main_setup_budget>20u)printf("NG+ %u points max",(unsigned)st_main_setup_budget);
    else
#endif
    printf("Allocate 20 points");
    for(i=0u;i<5u;i++){
        setup_label(skills,difficulty,i,selected);
        if(i<4u)skill_gauge(6u+i*2u,skills[i]);
    }
#ifdef ST_ACHIEVEMENT_REVIEW
    if(st_main_setup_choices!=1u)setup_label(skills,difficulty,5u,selected);
#endif
    setup_summary(remaining);
    setup_help(selected);
#ifdef ST_ACHIEVEMENT_REVIEW
    if(st_main_setup_choices!=1u)setup_text_row(16u,"UD/LR  Select: Name");
    else
#endif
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
