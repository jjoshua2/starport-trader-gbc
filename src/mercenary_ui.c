/* Original names and roster layout adapted for GBC.
 * Original names from Space Trader 1.2.2 Src/Global.c (Pieter Spronck).
 * GPL-2.0-or-later.
 */
#pragma bank 32
#include "cinematic.h"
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
 * to skills, loyalty or quest state. BG1 tiles 0..55 and 76..87. */
static const palette_color_t personnel_text[4]={RGB(1,4,9),RGB(8,13,19),RGB(20,23,25),RGB(31,29,22)};
/* Owner-selected C: left-hand portrait and aligned right-hand stats. */
static const palette_color_t personnel_focus[4]={
    RGB(3,12,13),RGB(7,18,19),RGB(16,25,25),RGB(29,31,28)
};
static const char *const skill_labels[4]={"Pilot","Fight","Trade","Repair"};
static void line(uint8_t y,const char *s){gotoxy(0,y);printf("%s",s);}

/* Two skill points per cell. Empty sockets are dots, current points
 * short cyan bars and gains tall green bars even with motion disabled.
 * BG1 77..82, palette 6 is exclusive to these meters. */
static const palette_color_t meter_ink[4]={
    RGB(1,4,9),RGB(7,13,18),RGB(11,24,29),RGB(18,31,20)
};
/* On dismissal, replace only the three changed-pair tiles with
 * striped amber segments. Keep the same tile IDs and meter footprint. */
static const uint8_t loss_tiles[][16]={
    {0,0, 0xe0,0xe0, 0xa0,0xa0, 0x46,0x40, 0xa6,0xa0, 0x40,0x40, 0xe0,0xe0, 0,0},
    {0,0, 0x0e,0x0e, 0x0a,0xea, 0x04,0xe4, 0x0a,0xea, 0x04,0xe4, 0x0e,0x0e, 0,0},
    {0,0, 0xee,0xee, 0xaa,0xaa, 0x44,0x44, 0xaa,0xaa, 0x44,0x44, 0xee,0xee, 0,0}
};
static const uint8_t meter_tiles[][16]={
    {0,0, 0,0, 0,0, 0x66,0, 0x66,0, 0,0, 0,0, 0,0}, /* empty */
    {0,0, 0,0, 0,0xe0, 0x06,0xe0, 0x06,0xe0, 0,0xe0, 0,0, 0,0}, /* current */
    {0,0, 0,0, 0,0xee, 0,0xee, 0,0xee, 0,0xee, 0,0, 0,0}, /* current, current */
    {0,0, 0xe0,0xe0, 0xe0,0xe0, 0xe6,0xe0, 0xe6,0xe0, 0xe0,0xe0, 0xe0,0xe0, 0,0}, /* gain */
    {0,0, 0x0e,0x0e, 0x0e,0xee, 0x0e,0xee, 0x0e,0xee, 0x0e,0xee, 0x0e,0x0e, 0,0}, /* current, gain */
    {0,0, 0xee,0xee, 0xee,0xee, 0xee,0xee, 0xee,0xee, 0xee,0xee, 0xee,0xee, 0,0} /* gain, gain */
};
/* A small embossed credit beside the selected person's recurring pay. */
static const uint8_t credit_tiles[64]={
    0x00,0x00,0x00,0x07,0x0f,0x1f,0x10,0x3f,0x27,0x78,0x2f,0x73,0x2f,0x74,0x2f,0x74,
    0x00,0x00,0x00,0xe0,0xf0,0xf8,0x08,0xfc,0xe6,0x1c,0xf6,0xcc,0xf6,0x0c,0xf6,0x0c,
    0x2f,0x73,0x13,0x3c,0x2f,0x1f,0x18,0x27,0x27,0x18,0x18,0x07,0x07,0x00,0x00,0x00,
    0xf6,0xcc,0xce,0x38,0xf6,0xf8,0x1a,0xe4,0xe6,0x18,0x1c,0xe0,0xe0,0x00,0x00,0x00
};
static void pay(uint8_t wage,uint16_t wages,uint8_t selected,uint8_t preview){
    static const uint8_t map[4]={83u,84u,85u,86u};
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(83u,4u,credit_tiles);
    VBK_REG=VBK_TILES;
    fill_bkg_rect_attributes(5u,8u,2u,2u,0x08u|ST_UI_CAUTION);
    fill_bkg_rect_attributes(8u,8u,12u,2u,ST_UI_CAUTION);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(5u,8u,2u,2u,map);
    gotoxy(8u,8u);
    if(preview){
        if(selected)printf("Save %u cr",(unsigned)wage);
        else if(wage)printf("+%u cr/warp",(unsigned)wage);
        else printf("Free");
        gotoxy(8u,9u);printf("Total %u cr",selected?wages-wage:wages+wage);
    }else{
        printf("%s",selected?"Crew pay":"Hire pay");
        gotoxy(8u,9u);printf("%u cr/warp",(unsigned)wage);
    }
}
static uint8_t skills(const STGame *g,uint8_t id,uint8_t selected,uint8_t preview){
    uint8_t i,x,value,after,kept,extent,changed=0u,tiles[9];
    uint8_t dismiss=preview && selected;
    set_bkg_palette(6u,1u,meter_ink);
    if(dismiss)set_bkg_palette_entry(6u,3u,RGB(31,25,12));
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(77u,3u,meter_tiles[0]);
    set_bkg_data(80u,3u,dismiss?loss_tiles[0]:meter_tiles[3]);
    VBK_REG=VBK_TILES;
    line(10u,dismiss?"Ship skills Now>New":preview?"Ship skills Now>Hire":!id?"Ship skills":selected?"Crew skills":"Hire skills");
    st_ui_color_row(10u,ST_UI_HEADING);
    for(i=0u;i<4u;i++){
        uint8_t y=11u+i;
        value=(preview || !id)?st_game_effective_skill(g,i):st_mercenary_skill(g,id,i);
        after=dismiss?st_game_skill_after_dismiss(g,selected-1u,i):
            preview?st_game_skill_after_hire(g,id,i):value;
        kept=dismiss?after:value;
        extent=dismiss?value:after;
        line(y,skill_labels[i]);
        for(x=0u;x<9u;x++){
            uint8_t first=2u*x;
            if(first>=extent)tiles[x]=77u;
            else if(first+1u<kept)tiles[x]=79u;
            else if(first<kept)tiles[x]=extent>kept?81u:78u;
            else tiles[x]=first+1u<extent?82u:80u;
        }
        set_bkg_tiles(6u,y,9u,1u,tiles);
        if(preview){
            gotoxy(value<10u?16u:15u,y);printf("%u%c",(unsigned)value,after!=value?'>':'=');
            if(after!=value){
                changed=1u;
                fill_bkg_rect_attributes(18u,y,2u,1u,dismiss?ST_UI_CAUTION:ST_UI_GOOD);
                VBK_REG=VBK_TILES;
            }
        }
        gotoxy(after<10u?19u:18u,y);printf("%u",(unsigned)after);
    }
    if(changed)st_cinematic_detail(dismiss?ST_DETAIL_DISMISS:ST_DETAIL_HIRE);
    return changed;
}
/* Keep BG1 tile zero blank while switching banks. The portrait owns it
 * again only after all shared meter cells have their final tile IDs. */
static void blank_zero(void){
    static const uint8_t blank[16]={0u};
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_data(0u,1u,blank);
    VBK_REG=VBK_TILES;
}
void st_personnel_clear_art(void) ST_GAME_BANKED {
    blank_zero();
    fill_bkg_rect(18u,3u,2u,1u,0u);
    fill_bkg_rect(0u,5u,7u,5u,0u);
    fill_bkg_rect(6u,11u,9u,4u,0u);
    fill_bkg_rect(0u,15u,20u,1u,0u);
}

void st_draw_mercenary_roster(const STGame *g,uint8_t selected,uint8_t confirm,uint8_t feedback,uint8_t redraw) ST_GAME_BANKED {
    uint8_t id,offer=st_mercenary_offer(g),i,preview;
    uint8_t hire_status=st_mercenary_hire_status(g,offer);
    uint8_t used=st_crew_occupied_berths(g),cap=st_crew_capacity(g->ship_type);
    uint16_t wages=st_crew_wages(g);
    if(!confirm && !selected && offer && hire_status!=ST_TRADE_OK)feedback=hire_status;
    blank_zero();
    if(redraw){
        /* Preserve the heading, portrait area, role labels and meter
         * attributes. Clear only fields that can shrink or change role. */
        if(feedback==ST_TRADE_OK){
            fill_bkg_rect(0u,4u,20u,1u,0u);
            fill_bkg_rect(5u,5u,15u,3u,0u);
        }
        fill_bkg_rect(5u,8u,15u,2u,0u);
        fill_bkg_rect_attributes(5u,5u,15u,5u,0u);
        VBK_REG=VBK_TILES;
        fill_bkg_rect(11u,10u,9u,1u,0u);
        fill_bkg_rect(15u,11u,5u,4u,0u);
        fill_bkg_rect_attributes(18u,11u,2u,4u,0u);
        VBK_REG=VBK_TILES;
        fill_bkg_rect(0u,15u,20u,2u,0u);
        fill_bkg_rect_attributes(0u,15u,20u,1u,0u);
        VBK_REG=VBK_TILES;
    }else{
        set_bkg_palette(0u,1u,personnel_text);
        st_ui_colors_begin(1u);
        set_bkg_palette(ST_UI_GOOD,1u,personnel_focus);
        st_console_heading(0u,ST_HEAD_ROSTER);
        st_console_rule(2u,ST_UI_INFO);
        st_ui_color_row(0u,ST_UI_HEADING);
        st_ui_color_row(1u,ST_UI_INFO);
        st_ui_color_row(3u,ST_UI_INFO);
        st_ui_color_row(4u,ST_UI_CAUTION);
        fill_bkg_rect_attributes(6u,11u,9u,4u,0x0eu);
        fill_bkg_rect_attributes(0u,5u,5u,5u,0x0fu);
        VBK_REG=VBK_TILES;
    }
    if(!redraw || feedback==ST_TRADE_OK){
        gotoxy(0,3);printf("Berths: %u/%u",(unsigned)used,(unsigned)cap);
        gotoxy(0,4);printf("Wages: %u cr/warp",wages);
    }
    for(i=0;i<3u;i++){
        id=i==0u ? offer : g->mercenaries.aboard[i-1u];
        gotoxy(5u,5u+i);
        putchar(selected==i?'>':' ');
        if(!redraw || feedback==ST_TRADE_OK)
            printf("%s %s",i==0u?"Hire":"Crew",id ? names[id-1u] : "-");
    }
    fill_bkg_rect_attributes(5u,5u+selected,15u,1u,ST_UI_GOOD);
    VBK_REG=VBK_TILES;
    id=selected==0u ? offer : g->mercenaries.aboard[selected-1u];
    if(!redraw || feedback==ST_TRADE_OK)st_personnel_draw_berths(3u,used,cap,ST_UI_INFO);
    preview=selected?(confirm && id):(hire_status==ST_TRADE_OK);
    if(id){
        pay(st_mercenary_wage(g,id),wages,selected,preview);
    }else{
        gotoxy(6u,9u);printf("%s",selected?"Empty berth":"No local hire");
    }
    if(!skills(g,id,selected,preview) && preview){
        if(confirm)line(16u,"No skill loss");
        else{
            line(15u,"No skill gain");
            st_ui_color_row(15u,ST_UI_CAUTION);
        }
    }else if(!confirm && feedback==ST_TRADE_NONE){
        st_personnel_load_rule();
        fill_bkg_rect_attributes(0u,15u,20u,1u,0x08u|ST_UI_INFO);
        VBK_REG=VBK_TILES;
        fill_bkg_rect(0u,15u,20u,1u,76u);
    }
    st_personnel_draw_portrait(id);
    if(!confirm)st_crew_idle(id);
    if(!confirm)line(16u,"Up/Dn: Select");
    st_ui_color_row(16u,ST_UI_INFO);
    if(confirm){
        line(15,"Confirm dismissal?");st_ui_color_row(15u,ST_UI_CAUTION);
        st_ui_action_footer(ST_CTL_CONFIRM,ST_CTL_CANCEL,0x80u);
    }else{
        if(feedback==ST_TRADE_NO_SLOT){line(15,"No free berth");st_ui_color_row(15u,ST_UI_DANGER);}
        else if(feedback==ST_TRADE_OK){
            if(selected)line(15,"Crew dismissed");
            else{
                /* New hires are appended to the compact roster. */
                uint8_t hired=g->mercenaries.aboard[g->mercenaries.aboard[1]?1u:0u];
                if(hired){gotoxy(0,15);printf("%s joined",names[hired-1u]);}
            }
            st_ui_color_row(15u,ST_UI_GOOD);
        }
        else if(feedback==ST_TRADE_UNAVAILABLE){line(15,"Unavailable");st_ui_color_row(15u,ST_UI_CAUTION);}
        st_ui_action_footer(id?(selected?ST_CTL_DISMISS:
            hire_status==ST_TRADE_OK?ST_CTL_HIRE:ST_CTL_NONE):ST_CTL_NONE,ST_CTL_BACK,0x80u);
    }
    VBK_REG=VBK_TILES;
}
