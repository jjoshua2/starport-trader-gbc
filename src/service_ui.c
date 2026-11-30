/* Native 20-column service confirmation. GPL-2.0-or-later. */
/* Keep the docking UI out of the crowded bank 2 service backend. */
#pragma bank 4
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "service_ui.h"
#include "encounter_ui.h"
#include "ui_colors.h"
#include "hangar.h"
static void amount(uint32_t value){
    char digits[11];
    uint8_t n=0u;
    do{digits[n++]=(char)('0'+value%10UL);value/=10UL;}while(value);
    while(n)putchar(digits[--n]);
}
void st_draw_ship_service_hint(const STGame *g,uint8_t choice) ST_GAME_BANKED {
    STServiceQuote q;
    fill_bkg_rect(0,14,20,1,0u);
    if(choice>1u)return;
    st_game_service_quote(g,choice+1u,&q);
    gotoxy(0,14);
    if(choice==0u){
        if(!q.fuel){printf(g->fuel>=st_game_fuel_tanks(g)?"Tank full":"Cannot afford fuel");return;}
        printf("+%u fuel: ",(unsigned)q.fuel);amount(q.fuel_cost);
    }else{
        if(!q.hull){printf(g->hull>=st_game_hull_max(g)?"Hull sound":"Cannot afford repair");return;}
        printf("+%u hull: ",(unsigned)q.hull);amount(q.repair_cost);
    }
    printf(" cr");
}
/* Native dashboard strip: 6 tiles per meter, four fill steps each.
 * Fuel and hull use both shape and condition color, never hidden values. */
static const uint8_t dock_gauge_tiles[80]={
    0xff,0x00,0x00,0xff,0xff,0x00,0xff,0x00,0xff,0x00,0xff,0x00,0x00,0xff,0xff,0x00,
    0xff,0x00,0x00,0xff,0xff,0xc0,0xff,0xc0,0xff,0xc0,0xff,0xc0,0x00,0xff,0xff,0x00,
    0xff,0x00,0x00,0xff,0xff,0xf0,0xff,0xf0,0xff,0xf0,0xff,0xf0,0x00,0xff,0xff,0x00,
    0xff,0x00,0x00,0xff,0xff,0xfc,0xff,0xfc,0xff,0xfc,0xff,0xfc,0x00,0xff,0xff,0x00,
    0xff,0x00,0x00,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0x00,0xff,0xff,0x00
};
static const palette_color_t dock_selected[4]={
    RGB(7,17,22),RGB(13,22,25),RGB(25,28,27),RGB(31,31,26)
};
static void dock_gauge(uint8_t x,uint8_t row,uint16_t value,uint16_t cap){
    uint8_t i,fill=0u,tiles[6],role;
    if(cap){
        if(value>cap)value=cap;
        fill=(uint8_t)(((uint32_t)value*24u+cap/2u)/cap);
    }
    for(i=0u;i<6u;i++){
        uint8_t step=fill>4u?4u:fill;
        tiles[i]=(uint8_t)(204u+step);fill-=step;
    }
    set_bkg_tiles(x,row,6u,1u,tiles);
    role=!cap || (uint32_t)value*4u<=cap?ST_UI_DANGER:
        (uint32_t)value*2u<=cap?ST_UI_CAUTION:ST_UI_GOOD;
    fill_bkg_rect_attributes(x,row,6u,1u,role);
}
static void dock_status(const STGame *g,uint8_t row){
    set_bkg_data(204u,5u,dock_gauge_tiles);
    gotoxy(0,row);putchar('F');
    gotoxy(8,row);putchar('H');
    dock_gauge(1u,row,g->fuel,st_game_fuel_tanks(g));
    dock_gauge(9u,row,g->hull,st_game_hull_max(g));
    VBK_REG=VBK_TILES;
}
static void dock_screen_begin(void){
    st_ui_colors_begin(1u);
    set_bkg_palette(6u,1u,dock_selected);
    st_ui_color_row(0u,ST_UI_HEADING);
    st_ui_color_row(17u,ST_UI_HEADING);
}
static void dock_focus(uint8_t row,uint8_t selected){
    fill_bkg_rect_attributes(0u,row,15u,1u,selected?6u:0u);
    VBK_REG=VBK_TILES;
}
void st_move_hub_cursor(uint8_t previous,uint8_t selected) ST_GAME_BANKED {
    if(previous==selected)return;
    gotoxy(0,st_hub_rows[previous]);putchar(' ');
    gotoxy(0,st_hub_rows[selected]);putchar('>');
    dock_focus(st_hub_rows[previous],0u);
    dock_focus(st_hub_rows[selected],1u);
}
void st_draw_service(const STGame *g,uint8_t choice,uint8_t serviced) ST_GAME_BANKED {
    static const char *const names[]={"REFUEL","REPAIR HULL","FUEL + REPAIR"};
    STServiceQuote q;
    uint8_t i;
    st_game_service_quote(g,choice+1u,&q);
    dock_screen_begin();
    gotoxy(0,3);printf("SERVICE SHIP");
    st_ui_color_row(3u,ST_UI_HEADING);
    gotoxy(0,4);printf("Credits: ");amount(g->credits);
    gotoxy(0,5);printf("Fuel: %u/%u",(unsigned)g->fuel,(unsigned)st_game_fuel_tanks(g));
    gotoxy(0,6);printf("Hull: %u/%u",(unsigned)g->hull,(unsigned)st_game_hull_max(g));
    for(i=0u;i<3u;i++){
        gotoxy(0,8u+i);printf("%c %s",choice==i?'>':' ',names[i]);
    }
    if(g->preferences&(ST_PREF_AUTO_FUEL|ST_PREF_AUTO_REPAIR)){
        gotoxy(0,11);printf("Auto uses surplus");
    }
    gotoxy(0,12);printf("Fuel +%u: ",(unsigned)q.fuel);amount(q.fuel_cost);printf(" cr");
    gotoxy(0,13);printf("Hull +%u: ",(unsigned)q.hull);amount(q.repair_cost);printf(" cr");
    gotoxy(0,14);printf("Total: ");amount(q.fuel_cost+q.repair_cost);printf(" cr");
    gotoxy(0,15);
    if(serviced){
        if(((choice+1u)&ST_SERVICE_FUEL) && g->fuel<st_game_fuel_tanks(g))printf("Partial service");
        else if(((choice+1u)&ST_SERVICE_REPAIR) && g->hull<st_game_hull_max(g))printf("Partial service");
        else printf("Service complete");
    }else if(choice==2u)printf("Fuel, then repairs");
    gotoxy(0,16);
    if(q.fuel||q.hull)printf("A: CONFIRM SERVICE");
    else if(g->fuel>=st_game_fuel_tanks(g)&&g->hull>=st_game_hull_max(g))printf("Ship fully serviced");
    else printf("No selected service");
    gotoxy(0,17);printf("B: BACK");
    st_ui_color_row(4u,ST_UI_INFO);
    st_ui_color_row(14u,ST_UI_INFO);
    if(serviced)st_ui_color_row(15u,ST_UI_GOOD);
    st_ui_color_row(16u,q.fuel||q.hull?ST_UI_GOOD:ST_UI_CAUTION);
    dock_status(g,7u);
    st_draw_dock_view(g->ship_type,5u);
    dock_focus(8u+choice,1u);
}

/* Bank the hub renderer separately to leave room for new controller paths. */
void st_draw_hub(const STGame *g,uint8_t selected,uint8_t feedback) ST_GAME_BANKED {
    static const char *const names[]={"MARKET","GALAXY MAP","SHIPYARD","SERVICE SHIP","BANK","CAREER"};
    uint8_t i;
    dock_screen_begin();
    gotoxy(0,3);printf("Credits: ");amount(g->credits);
    gotoxy(0,4);printf("Day %u Fuel %u/%u",(unsigned)g->days,(unsigned)g->fuel,(unsigned)st_game_fuel_tanks(g));
    gotoxy(0,5);printf("%s %u/%u bays",g->ship_type==ST_SHIP_GRASSHOPPER?"Grasshop.":st_shiptypes[g->ship_type].name,(unsigned)st_game_hold(g),(unsigned)st_game_cargo_bays(g));
    st_draw_encounter_notice(feedback,6u);
    for(i=0u;i<sizeof(st_hub_rows);++i){
        gotoxy(0,st_hub_rows[i]);printf("%c %s",i==selected?'>':' ',names[i]);
    }
    gotoxy(0,8);printf("L: MARKET  R: MAP");
    gotoxy(0,16);printf("A: OPEN B:TITLE");
    gotoxy(0,17);printf("START:SAVE SEL:INFO");
    st_ui_color_row(3u,ST_UI_INFO);
    st_ui_color_row(8u,ST_UI_INFO);
    dock_status(g,2u);
    st_draw_dock_view(g->ship_type,9u);
    dock_focus(st_hub_rows[selected],1u);
}

/* Original 2bpp service pictograms and native CGB palette bands.
 * Console font remains intact. All attributes are cleared on leaving. */
static const uint8_t tip_icons[128]={
    0x00,0x00,0x1f,0x1f,0x20,0x3f,0x2f,0x30,0x2f,0x30,0x20,0x3f,0x3f,0x3f,0x20,0x3f,0x00,0x00,0xc0,0xc0,0x60,0xe0,0x60,0xe0,0x78,0xf8,0x6c,0xe4,0xec,0xe4,0x6c,0xe4,0x20,0x3f,0x20,0x3f,0x20,0x3f,0x20,0x3f,0x3f,0x3f,0x3f,0x3f,0x00,0x00,0x00,0x00,0x6c,0xe4,0x6c,0xe4,0x6c,0xe4,0x6c,0xe4,0xec,0xec,0xf8,0xf8,0x00,0x00,0x00,0x00,
    0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x01,0x01,0x01,0x01,0x01,0x03,0x03,0x04,0x07,0x00,0x00,0x66,0x66,0x9a,0xfe,0x02,0xfe,0x06,0xfe,0x88,0xf8,0x18,0xf8,0x30,0xf0,0x08,0x0f,0x10,0x1f,0x21,0x3f,0x43,0x7f,0x46,0x7e,0x7c,0x7c,0x38,0x38,0x00,0x00,0x60,0xe0,0xc0,0xc0,0x80,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00
};
static const palette_color_t tip_colors[3][4]={
    {RGB(3,8,13),RGB(12,19,23),RGB(23,27,28),RGB(31,31,27)},
    {RGB(28,30,27),RGB(8,20,20),RGB(29,19,5),RGB(3,7,12)},
    {RGB(9,20,17),RGB(14,23,20),RGB(24,29,20),RGB(31,31,27)}
};
void st_clear_service_tip(void) ST_GAME_BANKED {
    fill_bkg_rect_attributes(0u,2u,20u,16u,0u);
}
void st_draw_service_tip(const STGame *g,uint8_t yes) ST_GAME_BANKED {
    uint8_t fuel=st_service_tip_pending(g)==ST_SERVICE_FUEL;
    static const uint8_t icon_tiles[4]={200u,201u,202u,203u};
    st_ui_colors_claim();
    set_bkg_palette(5u,3u,tip_colors[0]);
    set_bkg_data(200u,4u,tip_icons+(fuel?0u:64u));
    set_bkg_tiles(1u,5u,2u,2u,icon_tiles);
    fill_bkg_rect_attributes(1u,5u,2u,2u,6u);
    gotoxy(0,3);printf("FLIGHT TIP");
    fill_bkg_rect_attributes(0u,3u,20u,1u,5u);
    gotoxy(4,5);printf(fuel?"3 manual fills":"3 hull repairs");
    gotoxy(4,6);printf(fuel?"AUTO FUEL":"AUTO REPAIR");
    gotoxy(0,7);printf("Enable on arrival?");
    gotoxy(0,8);printf("Keeps voyage cash");
    gotoxy(0,9);printf("and trade money.");
    gotoxy(0,10);printf("Normal costs apply.");
    gotoxy(0,11);printf("%c YES",yes?'>':' ');
    gotoxy(0,12);printf("%c NO",yes?' ':'>');
    fill_bkg_rect_attributes(0u,yes?11u:12u,20u,1u,7u);
    fill_bkg_rect_attributes(0u,yes?12u:11u,20u,1u,0u);
    gotoxy(0,13);printf("Change in Options.");
    gotoxy(0,16);printf("D-PAD: SELECT");
    gotoxy(0,17);printf("A: OK   B: NO");
    fill_bkg_rect_attributes(0u,17u,20u,1u,5u);
    VBK_REG=VBK_TILES;
}
