/* Commander creation, original game skill allocation. GPL-2.0-or-later.
 * Keep setup data/art in an independent switchable ROM bank; bank 9
 * contains the dossier, rankings, equipment and career result screens. */
#include "cinematic.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#pragma bank 95
/* New Game+ adds challenge and expedition rows to the same skill editor. */
#include "ui_controls.h"
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "career_ui.h"
#include "ui_colors.h"
#include "main_screen.h"
#include "achievement_skin.h"
#include "frontier_ui.h"
#include "achievement_live.h"
#include "scenario_rules.h"
#include "console_art.h"
#include "ui_font.h"
#include "commission_tiles.h"
#include <string.h>
void st_refresh_setup_limits(void) ST_MAIN_BANKED {
    uint8_t i,total=0u;
    st_main_setup_budget=st_ach_live_setup_options(&st_main_setup_max_difficulty,&st_main_setup_choices);
    if(st_main_setup_choices==1u)st_desk.plus=0u;
    if(!st_desk.plus){
        st_main_setup_budget=20u;st_main_setup_choices=1u;
        st_desk.chosen=0u;
        if(st_main_setup_selection>=5u)st_main_setup_selection=0u;
    }
    if(!(st_main_setup_choices&(1u<<st_main_setup_choice)))st_main_setup_choice=0u;
    if(st_main_setup_difficulty>st_main_setup_max_difficulty)st_main_setup_difficulty=st_main_setup_max_difficulty;
    for(i=0u;i<4u;i++)total+=st_main_setup_skills[i];
    if(total>st_main_setup_budget)memset(st_main_setup_skills,5,sizeof(st_main_setup_skills));
}
/* Commit resets the next editor, never a canceled edit or the live game.
 * Extra points and challenge rules require an explicit choice each career. */
void st_setup_next_captain(void) ST_MAIN_BANKED {
    st_desk.plus=st_desk.chosen=st_desk.preferred=0u;
    st_main_setup_choice=st_main_setup_scenario=st_main_setup_selection=0u;
    memset(st_main_setup_skills,5,sizeof(st_main_setup_skills));
}
uint8_t st_setup_valid(void) ST_MAIN_BANKED {
    uint8_t i,total=0u;
    for(i=0u;i<4u;i++)total+=st_main_setup_skills[i];
    return total>=20u && total<=st_main_setup_budget && st_main_setup_difficulty<=st_main_setup_max_difficulty;
}
/* Screen order is skills, rule, level, Frontier. Classic skips both
 * optional rows. Only refresh the full panel when the help layout changes. */
uint8_t st_edit_setup(uint8_t key,uint8_t previous) ST_MAIN_BANKED {
    static const uint8_t up[]={6,0,1,2,5,3,4},down[]={1,2,3,5,6,4,0};
    if(st_desk.plus){
        if(key&J_UP)st_main_setup_selection=up[previous];
        else if(key&J_DOWN)st_main_setup_selection=down[previous];
        if(previous!=st_main_setup_selection &&
           (previous==SETUP_FRONTIER || st_main_setup_selection==SETUP_FRONTIER))return 1u;
    }else{
        if(key&J_UP)st_main_setup_selection=previous?previous-1u:4u;
        else if(key&J_DOWN)st_main_setup_selection=(previous+1u)%5u;
    }
    if(st_main_setup_selection<4u){
        if((key & J_LEFT) && st_main_setup_skills[st_main_setup_selection]>1u)st_main_setup_skills[st_main_setup_selection]--;
        if((key & J_RIGHT) && st_main_setup_skills[st_main_setup_selection]<10u &&
            st_main_setup_points_remaining()>0u)st_main_setup_skills[st_main_setup_selection]++;
    }else{
        if(st_main_setup_selection==5u && (key & (J_LEFT|J_RIGHT))){
            st_main_setup_choice=st_ach_setup_next(st_main_setup_choices,st_main_setup_choice,(uint8_t)(key & J_RIGHT));
            if(st_main_setup_choice)st_desk.chosen=F_NONE;
            return 1u;
        }
        if(st_main_setup_choice!=ST_SETUP_HARD_PLUS && st_main_setup_choice!=ST_SETUP_IMP_PLUS && st_main_setup_selection==4u){
            if((key & J_LEFT) && st_main_setup_difficulty>0u)st_main_setup_difficulty--;
            if((key & J_RIGHT) && st_main_setup_difficulty<st_main_setup_max_difficulty)st_main_setup_difficulty++;
        }
    }
    return 0u;
}
/* Bank 95 owns the expanded editor and its compact authored deck. Bank 30
 * retains the ordinary six-row panorama and the service renderers. The two
 * editors keep the same controller, rule choices and draft allocation. */
#define NIGHT RGB(1,4,9)
static const palette_color_t setup_ink[4]={NIGHT,RGB(5,10,16),RGB(13,22,26),RGB(31,30,25)};
static const palette_color_t brass_ink[4]={NIGHT,RGB(13,10,13),RGB(26,16,9),RGB(31,28,18)};
static const char *const skill_names[5]={"PILOT","FIGHTER","TRADER","ENGINEER","LEVEL"};
static const char *const level_names[5]={"BEGINNER","EASY","NORMAL","HARD","IMPOSSIBLE"};
static const char *const skill_help[5]={
    "Dodge and escape","Laser hit chance","Better trade prices",
    "Damage and repairs","Sets game challenge"
};
static const char *const rule_names[ST_SETUP_CHOICE_COUNT]={
    "Classic","Hard+","Impossible+","Warzone","Trade Embargo","Police State","Wormhole Net"
};
/* Two independent half-cell segments, matching the ordinary editor's ten
 * steps in five cells. BG0 236..238 is separate from the font and caps. */
#define BAR 236u
static const uint8_t skill_segments[48]={
    0,0, 0,0, 0xee,0, 0xee,0,    0xee,0,    0xee,0, 0xee,0,    0,0,
    0,0, 0,0, 0xee,0xe0, 0x0e,0xe0, 0x0e,0xe0, 0x0e,0xe0, 0xee,0,    0,0,
    0,0, 0,0, 0xee,0xee, 0,0xee,   0,0xee,   0,0xee,   0xee,0,    0,0
};
static void text_row(uint8_t y,const char *s,uint8_t role,uint8_t centered){
    uint8_t tiles[20]={0},i=0u,x=0u;
    if(centered)x=(20u-(uint8_t)strlen(s))/2u;
    while(x<20u && s[i])tiles[x++]=(uint8_t)(s[i++]-' ');
    VBK_REG=VBK_TILES;set_bkg_tiles(0u,y,20u,1u,tiles);
    fill_bkg_rect_attributes(0u,y,20u,1u,role);VBK_REG=VBK_TILES;
}
static void deck(void){
    set_bkg_palette(0u,1u,setup_ink);st_ui_colors_begin(1u);
    set_bkg_palette(6u,1u,brass_ink);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,sizeof(commission_tiles)/16u,commission_tiles);
    set_bkg_tiles(0u,1u,20u,3u,commission_attrs);
    VBK_REG=VBK_TILES;set_bkg_tiles(0u,1u,20u,3u,commission_map);
}
/* No caller-bank string pointers: the guides and unused-points page use
 * this same footer. Its palette7 and BG0 95/96 never overlap the deck. */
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
static void shortcut(uint8_t selected,uint8_t remaining){
    uint8_t valid=remaining<=st_main_setup_budget-20u;
    text_row(15u,selected==SETUP_FRONTIER?
        (st_main_setup_choice?"Set Rule to Standard":"Select: Charters"):selected==4u?"Select: Level guide":
        valid?"SEL: Name Start: OK":"Select: Name",ST_UI_INFO,1u);
}
static void edit_hint(uint8_t selected,uint8_t remaining){
    const char *hint="Up/Dn Pick L/R Edit";
    if(st_desk.plus && remaining>st_main_setup_budget-20u)hint="Assign at least 20";
    else if(selected==SETUP_FRONTIER)hint=st_main_setup_choice?"Up twice for Rule":"L/R: On or Off";
    else if(st_desk.plus && remaining)hint="Bonus pts optional";
    text_row(16u,hint,ST_UI_INFO,1u);
}
static void setup_summary(uint8_t remaining){
    char text[21];uint8_t valid=remaining<=st_main_setup_budget-20u;
    sprintf(text,"Used: %u/%u Left: %u",(unsigned)(st_main_setup_budget-remaining),
        (unsigned)st_main_setup_budget,(unsigned)remaining);
    text_row(6u,text,valid?ST_UI_GOOD:ST_UI_CAUTION,0u);
    if(!st_desk.plus)text_row(13u,!valid?"Assign at least 20":remaining?"Bonus pts optional":"All points assigned",
        !valid?ST_UI_CAUTION:ST_UI_INFO,1u);
    shortcut(st_main_setup_selection,remaining);
    st_draw_setup_action_footer(!valid?ST_SETUP_FOOTER_BLOCKED:
        (remaining||st_main_setup_choice)?ST_SETUP_FOOTER_REVIEW:ST_SETUP_FOOTER_CONFIRM);
}
static const char *const names[]={"No expedition","Pathfinder","Lifeline","Silent Cargo","Frontier Shield"};
void st_front_summary(void) ST_GAME_BANKED {
    if(!st_desk.plus)return;
    text_row(6u,st_desk.chosen?names[st_desk.chosen]:
             st_main_setup_choice?rule_names[st_main_setup_choice]:"NG+ / No expedition",ST_UI_GOOD,1u);
    text_row(7u,level_names[st_ach_setup_level(st_main_setup_choice,st_main_setup_difficulty)],ST_UI_INFO,1u);
}
static void setup_help(uint8_t selected){
    const char *help=selected==SETUP_FRONTIER?(st_main_setup_choice?"Challenge active":names[st_desk.chosen]):
        selected==5u?(st_desk.chosen?"Turns Frontier off":"Review before start"):
        selected==4u && (st_main_setup_choice==ST_SETUP_HARD_PLUS || st_main_setup_choice==ST_SETUP_IMP_PLUS)?
        "Fixed by challenge":selected==4u && st_main_setup_max_difficulty==3u?
        "Moon unlocks IMP.":skill_help[selected];
    text_row(14u,help,ST_UI_INFO,1u);
    shortcut(selected,st_main_setup_points_remaining());
}
static void setup_label(const uint8_t skills[4],uint8_t difficulty,uint8_t index,uint8_t selected){
    uint8_t y=index<4u?7u+index:index==5u?11u:12u;
    char text[21];
    if(index==5u){
        const char *rule=st_desk.chosen==F_SILENT?"Police State":
            st_desk.plus && !st_main_setup_choice?"Standard":rule_names[st_main_setup_choice];
        sprintf(text,"%cRULE: %s",index==selected?'>':' ',rule);
    }
    else if(index<4u)sprintf(text,"%c%s:",index==selected?'>':' ',skill_names[index]);
    else sprintf(text,"%cLEVEL: %s",index==selected?'>':' ',level_names[st_ach_setup_level(st_main_setup_choice,difficulty)]);
    text_row(y,text,index==selected?ST_UI_HEADING:0u,0u);
    if(index<4u){
        uint8_t row[8]={0},i,v=skills[index];
        if(v==10u)row[0]='1'-' ';
        row[1]=(uint8_t)('0'-' '+v%10u);
        for(i=3u;i<8u;i++){row[i]=BAR+(v>1u?2u:v);v=v>1u?v-2u:0u;}
        set_bkg_tiles(11u,y,8u,1u,row);
    }
}
void st_draw_setup(const uint8_t skills[4],uint8_t difficulty,uint8_t selected,uint8_t remaining,const char *name) __banked {
    uint8_t i;char text[21];deck();
    set_bkg_data(BAR,3u,skill_segments);
    st_console_heading(0u,ST_HEAD_SETUP);st_ui_color_row(0u,ST_UI_HEADING);
    text_row(4u,name[0]?name:"AUTO NAME",ST_UI_CAUTION,1u);
    if(st_main_setup_budget>20u)sprintf(text,"NG+ %u points max",(unsigned)st_main_setup_budget);
    else strcpy(text,"Allocate 20 points");
    text_row(5u,text,0u,1u);
    for(i=0u;i<6u;i++)setup_label(skills,difficulty,i,selected);
    setup_summary(remaining);setup_help(selected);
    if(st_desk.plus){
        sprintf(text,"%cFRONTIER: %s",selected==SETUP_FRONTIER?'>':' ',st_desk.chosen?"On":"Off");
        text_row(13u,text,selected==SETUP_FRONTIER?ST_UI_HEADING:0u,0u);
    }
    edit_hint(selected,remaining);
}
/* Same-page edits touch only labels, gauges, summary and help. No art/font
 * reload, full clear or save change. Only the last edit gets a cue. */
void st_update_setup(const uint8_t skills[4],uint8_t difficulty,uint8_t previous,
                     uint8_t selected,uint8_t remaining,uint8_t old_remaining) __banked {
    if(previous!=selected){setup_label(skills,difficulty,previous,selected);setup_help(selected);}
    setup_label(skills,difficulty,selected,selected);
    if(remaining!=old_remaining){
        setup_summary(remaining);
        if(st_desk.plus)edit_hint(selected,remaining);
    }
    st_setup_delta(remaining,old_remaining);
}
void st_draw_unused_points(void) __banked {
    uint8_t remaining=st_main_setup_points_remaining();
    uint8_t used=st_main_setup_budget-remaining;char text[21];
    deck();text_row(0u,"UNUSED SKILL POINTS",ST_UI_HEADING,1u);
#ifdef ST_UI_FONT_PREVIEW
    st_ui_load_uppercase();st_ui_emphasize_text(0u,0u,"UNUSED SKILL POINTS");
#endif
    text_row(4u,st_main_setup_name[0]?st_main_setup_name:"AUTO NAME",ST_UI_CAUTION,1u);
    sprintf(text,"Used: %u/%u",(unsigned)used,(unsigned)st_main_setup_budget);
    text_row(6u,text,ST_UI_INFO,1u);
    sprintf(text,"%u point%s unused",(unsigned)remaining,remaining==1u?"":"s");
    text_row(7u,text,ST_UI_CAUTION,1u);
    text_row(9u,"Start without them?",0u,1u);
    if(st_desk.chosen){
        text_row(11u,"Frontier enabled",ST_UI_GOOD,1u);
        text_row(12u,"Bonus points stay",ST_UI_INFO,1u);
        text_row(13u,"available next run.",ST_UI_INFO,1u);
    }else if(used==20u && st_main_setup_difficulty==4u && st_main_setup_choice==ST_SETUP_CLASSIC){
        text_row(11u,"THE PURIST",ST_UI_GOOD,1u);
#ifdef ST_UI_FONT_PREVIEW
        st_ui_emphasize_text(5u,11u,"THE PURIST");
#endif
        text_row(12u,"Eligible: win on",0u,1u);
        text_row(13u,"Impossible with 20",0u,1u);
        text_row(14u,"starting points.",0u,1u);
    }else{
        text_row(11u,"Bonus points stay",ST_UI_INFO,1u);
        text_row(12u,"available next run.",ST_UI_INFO,1u);
    }
    st_console_rule(15u,ST_UI_INFO);
    st_draw_setup_action_footer(ST_SETUP_FOOTER_UNUSED);
}

#else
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
    st_setup_delta(remaining,old_remaining);
}

#endif
