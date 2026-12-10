/* Original names and roster layout adapted for GBC.
 * Original names from Space Trader 1.2.2 Src/Global.c (Pieter Spronck).
 * GPL-2.0-or-later.
 */
#pragma bank 13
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
/* Six distinct original portrait silhouettes, each in five fixed ink
 * treatments, give every named crew member a stable unique identity.
 * No relationship between portrait/ink and skills, loyalty or quest state.
 * Art uses BG bank 1, tiles 0..27 and palettes 6/7 only on this page. */
static const palette_color_t personnel_text[4]={RGB(1,4,9),RGB(8,13,19),RGB(20,23,25),RGB(31,29,22)};
static const char *const skill_labels[4]={"Pilot","Fighter","Trade","Repair"};
static void line(uint8_t y,const char *s){gotoxy(0,y);printf("%s",s);}
static void skill_meter(uint8_t row,uint8_t value){
    uint8_t j,remaining=value;
    for(j=0u;j<5u;j++){
        uint8_t p=remaining>=2u?2u:remaining;
        set_bkg_tile_xy(10u+j,row,25u+p);
        set_bkg_attribute_xy(10u+j,row,0x0eu);
        remaining-=p;
    }
    VBK_REG=VBK_TILES;
}
void st_draw_mercenary_roster(const STGame *g,uint8_t selected,uint8_t confirm,uint8_t feedback) ST_GAME_BANKED {
    uint8_t id,offer=st_mercenary_offer(g),i,value;
    set_bkg_palette(0u,1u,personnel_text);
    st_ui_colors_begin(1u);
    line(3,"PERSONNEL ROSTER");
    st_ui_color_row(3u,ST_UI_HEADING);
    gotoxy(0,4);printf("Berths: %u/%u",(unsigned)st_crew_occupied_berths(g),(unsigned)st_crew_capacity(g->ship_type));
    gotoxy(0,5);printf("Wages: %u cr/warp",(unsigned)st_crew_wages(g));
    st_ui_color_row(4u,ST_UI_INFO);
    for(i=0;i<3u;i++){
        id=i==0u ? offer : g->mercenaries.aboard[i-1u];
        gotoxy(0,(uint8_t)(7u+i));
        printf("%c%s %s",selected==i?'>':' ',i==0u?"Hire:":"Crew:",id ? names[id-1u] : "None");
    }
    st_ui_color_row(7u+selected,ST_UI_HEADING);
    id=selected==0u ? offer : g->mercenaries.aboard[selected-1u];
    st_personnel_draw_portrait(id);
    if(id){
        for(i=0u;i<4u;i++){
            value=st_mercenary_skill(g,id,i);
            gotoxy(0,10u+i);printf("%s %u",skill_labels[i],(unsigned)value);
            skill_meter(10u+i,value);
        }
        gotoxy(0,14);printf("Pay: %u cr",(unsigned)st_mercenary_wage(g,id));
    }else{
        line(11u,selected?"Empty berth":"No local hire");
        line(13u,"Up/Dn: Select");
    }
    if(confirm){
        line(15,"Confirm dismissal?");st_ui_color_row(15u,ST_UI_CAUTION);
        st_ui_footer_text("A: Yes     B: Cancel");
    }else{
        if(feedback==ST_TRADE_NO_SLOT){line(15,"No free berth");st_ui_color_row(15u,ST_UI_DANGER);}
        else if(feedback==ST_TRADE_OK){line(15,"Roster updated");st_ui_color_row(15u,ST_UI_GOOD);}
        else if(feedback==ST_TRADE_UNAVAILABLE){line(15,"Unavailable");st_ui_color_row(15u,ST_UI_CAUTION);}
        st_ui_footer_text(id ? (selected==0u?"A: Hire      B: Back":"A: Dismiss   B: Back"):"             B: Back");
    }
    st_ui_color_row(17u,ST_UI_INFO);
    VBK_REG=VBK_TILES;
}
