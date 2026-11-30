/* Native 20-column service confirmation. GPL-2.0-or-later. */
#pragma bank 2
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "service_ui.h"
#include "encounter_ui.h"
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
void st_draw_service(const STGame *g,uint8_t choice,uint8_t serviced) ST_GAME_BANKED {
    static const char *const names[]={"REFUEL","REPAIR HULL","FUEL + REPAIR"};
    STServiceQuote q;
    uint8_t i;
    st_game_service_quote(g,choice+1u,&q);
    gotoxy(0,3);printf("SERVICE SHIP");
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
    if(serviced)printf("Service complete");
    else if(choice==2u)printf("Fuel first, then hull");
    gotoxy(0,16);
    if(q.fuel||q.hull)printf("A: CONFIRM SERVICE");
    else if(g->fuel>=st_game_fuel_tanks(g)&&g->hull>=st_game_hull_max(g))printf("Ship fully serviced");
    else printf("No selected service");
    gotoxy(0,17);printf("B: BACK");
}

/* Bank the hub renderer separately to leave room for new controller paths. */
void st_draw_hub(const STGame *g,uint8_t selected,uint8_t feedback) ST_GAME_BANKED {
    static const char *const names[]={"MARKET","GALAXY MAP","SHIPYARD","SERVICE SHIP","BANK","CAREER"};
    uint8_t i;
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
}
