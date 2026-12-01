/* Native 20-column service confirmation. GPL-2.0-or-later. */
/* Keep all banked dashboard code in spare ROM bank 30, avoiding
 * overflow of bank 2 in both production and the full quest-seed reference.
 * Rare service tips remain in their separate bank-4 module. */
#pragma bank 30
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "service_ui.h"
#include "encounter_ui.h"
#include "ui_colors.h"
#include "hangar.h"
#include "encounter_game.h"
/* Fixed decimal places avoid slow 32-bit division on the SM83.
 * Each place takes at most nine subtractions; full uint32_t range. */
static void amount(uint32_t value){
    static const uint32_t places[]={1000000000UL,100000000UL,10000000UL,
        1000000UL,100000UL,10000UL,1000UL,100UL,10UL,1UL};
    uint8_t i,started=0u;
    for(i=0u;i<10u;i++){
        uint32_t place=places[i];
        char digit='0';
        while(value>=place){value-=place;++digit;}
        if(digit!='0'||started||i==9u){putchar(digit);started=1u;}
    }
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
        /* Fresh/resumed healthy ships have full meters. Avoid two
         * 32-bit divisions in that common case; partial fill is unchanged. */
        if(value>=cap){value=cap;fill=24u;}
        else if(value)fill=(uint8_t)(((uint32_t)value*24u+cap/2u)/cap);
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
static void dock_focus(uint8_t row,uint8_t selected,uint8_t width){
    fill_bkg_rect_attributes(0u,row,width,1u,selected?6u:0u);
    VBK_REG=VBK_TILES;
}
/* Screen-local layout state, never saved. The other seven ports retain
 * their existing coordinates until the T7 visual design is approved. */
static uint8_t terminal_active;
static const uint8_t terminal_x[]={1u,7u,0u,11u,14u,1u};
static const uint8_t terminal_w[]={8u,12u,10u,9u,6u,8u};
static void terminal_focus(uint8_t item,uint8_t selected){
    fill_bkg_rect_attributes(terminal_x[item],st_hub_rows[item],terminal_w[item],1u,selected?6u:0u);
    VBK_REG=VBK_TILES;
}
void st_move_hub_cursor(uint8_t previous,uint8_t selected) ST_GAME_BANKED {
    if(previous==selected)return;
    if(terminal_active){
        gotoxy(terminal_x[previous],st_hub_rows[previous]);putchar(' ');
        gotoxy(terminal_x[selected],st_hub_rows[selected]);putchar('>');
        terminal_focus(previous,0u);
        terminal_focus(selected,1u);
        return;
    }
    gotoxy(0,st_hub_rows[previous]);putchar(' ');
    gotoxy(0,st_hub_rows[selected]);putchar('>');
    dock_focus(st_hub_rows[previous],0u,12u);
    dock_focus(st_hub_rows[selected],1u,12u);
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
    st_draw_dock_view(g,5u);
    dock_focus(8u+choice,1u,15u);
}

/* The console font maps ASCII to tile c-' '. Batch each unchanged
 * literal/menu row instead of printf and individual VRAM character writes.
 * Never touch the art's columns: the longest prefixed menu is 12 cells.
 * Numeric fields still use their existing exact formatters. */
static void hub_text_at(uint8_t x,uint8_t row,const char *s,uint8_t menu){
    uint8_t tiles[20],n=0u;
    if(menu){tiles[n++]=menu==2u?'>'-' ':0u;tiles[n++]=0u;}
    while(n<(uint8_t)(20u-x) && *s)tiles[n++]=(uint8_t)(*s++-' ');
    VBK_REG=VBK_TILES;
    set_bkg_tiles(x,row,n,1u,tiles);
}
static void hub_text(uint8_t row,const char *s,uint8_t menu){hub_text_at(0u,row,s,menu);}
/* Bank the hub renderer separately to leave room for new controller paths. */
void st_draw_hub(const STGame *g,uint8_t selected,uint8_t feedback) ST_GAME_BANKED {
    static const char *const names[]={"MARKET","GALAXY MAP","SHIPYARD","SERVICE","BANK","CAREER"};
    uint8_t i;
    terminal_active=g->galaxy.systems[g->current].market.tech==7u;
    dock_screen_begin();
    if(terminal_active)st_draw_dock_view(g,7u);
    gotoxy(0,3);printf("Credits: ");amount(g->credits);
    gotoxy(0,4);printf("Day %u Fuel %u/%u",(unsigned)g->days,(unsigned)g->fuel,(unsigned)st_game_fuel_tanks(g));
    gotoxy(0,5);printf("%s %u/%u bays",g->ship_type==ST_SHIP_GRASSHOPPER?"Grasshop.":st_shiptypes[g->ship_type].name,(unsigned)st_game_hold(g),(unsigned)st_game_cargo_bays(g));
    if(terminal_active && feedback!=ST_ENC_OUTCOME_ADVANCED && feedback!=ST_ENC_OUTCOME_STILL_FIGHTING){
        /* Never paint a disclosed encounter warning over noisy scenery. */
        fill_bkg_rect(0u,6u,20u,1u,0u);
        fill_bkg_rect_attributes(0u,6u,20u,1u,ST_UI_CAUTION);
        VBK_REG=VBK_TILES;
    }
    st_draw_encounter_notice(feedback,6u);
    for(i=0u;i<sizeof(st_hub_rows);++i){
        if(terminal_active)hub_text_at(terminal_x[i],st_hub_rows[i],names[i],i==selected?2u:1u);
        else hub_text(st_hub_rows[i],names[i],i==selected?2u:1u);
    }
    hub_text(8u,"L:MKT R:MAP",0u);
    hub_text(16u,"A: OPEN B:TITLE",0u);
    hub_text(17u,"START:SAVE SEL:INFO",0u);
    st_ui_color_row(3u,ST_UI_INFO);
    if(terminal_active){
        fill_bkg_rect_attributes(0u,8u,11u,1u,ST_UI_INFO);
        VBK_REG=VBK_TILES;
        dock_status(g,2u);
        terminal_focus(selected,1u);
    }else{
        st_ui_color_row(8u,ST_UI_INFO);
        dock_status(g,2u);
        st_draw_dock_view(g,7u);
        dock_focus(st_hub_rows[selected],1u,12u);
    }
}

