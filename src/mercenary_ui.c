/* Original names and roster layout adapted for GBC.
 * Original names from Space Trader 1.2.2 Src/Global.c (Pieter Spronck).
 * GPL-2.0-or-later.
 */
#pragma bank 13
#include "ui_controls.h"
#include "console_art.h"
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "crew.h"
#include "mercenary_ui.h"
#include "ui_colors.h"
#include "personnel_art.h"
static const char *const names[ST_MERC_ZEETHIBAL]={
    "Alyssa","Armatur","Bentos","C2U2","Chi'Ti","Crystal","Dane","Deirdre",
    "Doc","Draco","Iranda","Jeremiah","Jujubal","Krydon","Luis","Mercedez",
    "Milete","Muri-L","Mystyc","Nandi","Orestes","Pancho","PS37","Quarck",
    "Sosumi","Uma","Wesley","Wonton","Yorvick","Zeethibal"
};
/* Thirty stable individual portraits: six base silhouettes with unique
 * identity-specific features, not just palette changes. No relationship
 * to skills, loyalty or quest state. BG1 tiles 0..55 and 76, palettes 6/7. */
static const palette_color_t personnel_text[4]={RGB(1,4,9),RGB(8,13,19),RGB(20,23,25),RGB(31,29,22)};
/* Owner-selected C: left-hand portrait and aligned right-hand stats. */
static const palette_color_t personnel_focus[4]={
    RGB(3,12,13),RGB(7,18,19),RGB(16,25,25),RGB(29,31,28)
};
static const char *const skill_labels[4]={"Pilot","Fighter","Trade","Repair"};
static void line(uint8_t y,const char *s){gotoxy(0,y);printf("%s",s);}
static void skill_meter(uint8_t row,uint8_t value){
    uint8_t j,remaining=value;
    for(j=0u;j<5u;j++){
        uint8_t p=remaining>=2u?2u:remaining;
        set_bkg_tile_xy(15u+j,row,25u+p);
        set_bkg_attribute_xy(15u+j,row,0x0eu);
        remaining-=p;
    }
    VBK_REG=VBK_TILES;
}
void st_draw_mercenary_roster(const STGame *g,uint8_t selected,uint8_t confirm,uint8_t feedback) ST_GAME_BANKED {
    uint8_t id,offer=st_mercenary_offer(g),i,value,after,preview;
    uint8_t hire_status=st_mercenary_hire_status(g,offer);
    if(!confirm && !selected && offer && hire_status!=ST_TRADE_OK)feedback=hire_status;
    set_bkg_palette(0u,1u,personnel_text);
    st_ui_colors_begin(1u);
    set_bkg_palette(ST_UI_GOOD,1u,personnel_focus);
    st_console_heading(0u,ST_HEAD_ROSTER);
    st_console_rule(2u,ST_UI_INFO);
    st_ui_color_row(0u,ST_UI_HEADING);
    st_ui_color_row(1u,ST_UI_INFO);
    gotoxy(0,3);printf("Berths: %u/%u",(unsigned)st_crew_occupied_berths(g),(unsigned)st_crew_capacity(g->ship_type));
    gotoxy(0,4);printf("Wages: %u cr/warp",(unsigned)st_crew_wages(g));
    st_ui_color_row(3u,ST_UI_INFO);
    st_ui_color_row(4u,ST_UI_CAUTION);
    for(i=0;i<3u;i++){
        id=i==0u ? offer : g->mercenaries.aboard[i-1u];
        gotoxy(0,(uint8_t)(6u+i));
        printf("%c%s %s",selected==i?'>':' ',i==0u?"Hire:":"Crew:",id ? names[id-1u] : "None");
    }
    st_ui_color_row(6u+selected,ST_UI_GOOD);
    id=selected==0u ? offer : g->mercenaries.aboard[selected-1u];
    st_personnel_draw_portrait(id);
    st_personnel_draw_berths(3u,st_crew_occupied_berths(g),st_crew_capacity(g->ship_type),6u);
    if(id){
        preview=(uint8_t)(!selected && hire_status==ST_TRADE_OK);
        gotoxy(6u,9u);printf("%s",preview?"Ship now>hire":selected?"Crew skills":"Hire skills");
        fill_bkg_rect_attributes(6u,9u,14u,1u,ST_UI_INFO);
        VBK_REG=VBK_TILES;
        for(i=0u;i<4u;i++){
            gotoxy(6u,10u+i);printf("%s",skill_labels[i]);
            if(preview){
                value=st_game_effective_skill(g,i);after=st_game_skill_after_hire(g,id,i);
                gotoxy(value<10u?15u:14u,10u+i);printf("%u",(unsigned)value);
                gotoxy(16u,10u+i);putchar('>');
                gotoxy(after<10u?18u:17u,10u+i);printf("%u",(unsigned)after);
                if(after>value)fill_bkg_rect_attributes(17u,10u+i,2u,1u,ST_UI_GOOD);
                VBK_REG=VBK_TILES;
            }else{
                value=st_mercenary_skill(g,id,i);
                gotoxy(value<10u?14u:13u,10u+i);printf("%u",(unsigned)value);
                skill_meter(10u+i,value);
            }
        }
        gotoxy(6u,14);printf("Pay %ucr/warp",(unsigned)st_mercenary_wage(g,id));
        fill_bkg_rect_attributes(6u,14u,14u,1u,ST_UI_CAUTION);
        VBK_REG=VBK_TILES;
    }else{
        gotoxy(6u,11u);printf("%s",selected?"Empty berth":"No local hire");
    }
    st_personnel_load_rule();
    if(!confirm && feedback==ST_TRADE_NONE){
        fill_bkg_rect(0u,15u,20u,1u,76u);
        fill_bkg_rect_attributes(0u,15u,20u,1u,0x0eu);
        VBK_REG=VBK_TILES;
    }
    if(!confirm)line(16u,"Up/Dn: Select");
    st_ui_color_row(16u,ST_UI_INFO);
    if(confirm){
        line(15,"Confirm dismissal?");st_ui_color_row(15u,ST_UI_CAUTION);
        st_ui_action_footer(ST_CTL_CONFIRM,ST_CTL_CANCEL,0x80u);
    }else{
        if(feedback==ST_TRADE_NO_SLOT){line(15,"No free berth");st_ui_color_row(15u,ST_UI_DANGER);}
        else if(feedback==ST_TRADE_OK){line(15,"Roster updated");st_ui_color_row(15u,ST_UI_GOOD);}
        else if(feedback==ST_TRADE_UNAVAILABLE){line(15,"Unavailable");st_ui_color_row(15u,ST_UI_CAUTION);}
        st_ui_action_footer(id?(selected?ST_CTL_DISMISS:
            hire_status==ST_TRADE_OK?ST_CTL_HIRE:ST_CTL_NONE):ST_CTL_NONE,ST_CTL_BACK,0x80u);
    }
    VBK_REG=VBK_TILES;
}
