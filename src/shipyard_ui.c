/* Banked ship selection and transfer confirmation UI. GPL-2.0-or-later. */
#ifdef __SDCC
#pragma bank 15
#endif
#include "ui_controls.h"
#include "console_art.h"
#include <gbdk/console.h>
#include <stdio.h>
#include "shipyard_ui.h"
#include "crew.h"
#include "ui_colors.h"
#include <gb/gb.h>
#include <gb/cgb.h>
#include "cargo_quests.h"
#include "hangar.h"
static void print_credits(uint32_t value) {
    char digits[11];
    uint8_t n=0,i;
    do {
        digits[n++]=(char)('0'+(uint8_t)(value%10UL));
        value/=10UL;
    }while(value && n<10);
    for(i=0;i<n/2u;i++){
        char swap=digits[i];
        digits[i]=digits[n-1u-i];
        digits[n-1u-i]=swap;
    }
    digits[n]='\0';
    printf("%s",digits);
}

/* End the number one cell before the hull portrait. */
static void ship_stat(uint8_t row,const char *label,uint16_t value){
    gotoxy(0,row);printf("%s",label);
    gotoxy(value>=100u?8u:value>=10u?9u:10u,row);
    printf("%u",(unsigned)value);
    fill_bkg_rect_attributes(8u,row,3u,1u,ST_UI_INFO);
    VBK_REG=VBK_TILES;
}
void st_draw_ship_offer(const STGame *g,uint8_t chosen_ship,uint8_t confirm,uint8_t ship_keep) ST_GAME_BANKED {
    uint8_t i;
    const STShipType *ship=&st_shiptypes[chosen_ship];
    uint8_t owned=st_game_ship_transfer_mask(g,g->ship_type);
    uint8_t choosing=(uint8_t)(confirm && owned);
    uint8_t pests=(uint8_t)(chosen_ship!=g->ship_type && st_tribbles(g)!=0u);
    uint8_t keep=choosing?ship_keep:st_game_ship_transfer_mask(g,chosen_ship);
    int32_t delta;
    uint8_t status=st_game_ship_offer(g,chosen_ship,keep,&delta);
    st_ui_colors_begin(1u);
    st_console_heading(0u,confirm?ST_HEAD_TRADE:ST_HEAD_SHIP);
    st_ui_color_row(0u,ST_UI_HEADING);
    st_ui_color_row(1u,ST_UI_INFO);
    st_console_rule(2u,ST_UI_INFO);
    gotoxy(0,3);printf("SHIP %u / 10",(unsigned)(chosen_ship+1u));
    st_ui_color_row(3u,pests?ST_UI_CAUTION:ST_UI_HEADING);
    st_ui_color_row(4u,ST_UI_INFO);
    gotoxy(0,4);printf("%s",ship->name);
    /* Row 5 has twelve text cells before the optional hull art. */
    if(pests){gotoxy(12u,3u);printf("TRIBBLES");gotoxy(0,5);printf("Hull base25");putchar('%');}
    if(choosing){
        static const char *const rare[]={"Laser","Shield","Compactor"};
        for(i=0u;i<3u;i++)if(owned&(1u<<i)){
            gotoxy(0,(uint8_t)(6u+i));printf("%s: %s",rare[i],ship_keep&(1u<<i)?"KEEP":"SELL");
        }
        gotoxy(0,9);printf("L/R: Change gear");
        if(!st_game_ship_gear_fits(g,chosen_ship)){gotoxy(0,10);printf("No slot = sold");}
    }else{
        ship_stat(6u,"Cargo",ship->cargo_bays);
        ship_stat(7u,"Fuel",ship->fuel_tanks);
        ship_stat(8u,"Hull",ship->hull_strength);
        ship_stat(9u,"Cr/fuel",ship->fuel_cost);
        gotoxy(0,10);printf("W:%u S:%u G:%u",(unsigned)ship->weapon_slots,
          (unsigned)ship->shield_slots,(unsigned)ship->gadget_slots);
    }
    gotoxy(0,11);
    if(chosen_ship==g->ship_type)printf("CURRENT SHIP");
    else if(g->galaxy.systems[g->current].market.tech<ship->min_tech)
         printf("NOT SOLD HERE");
    else if(st_reactor_active(g))printf("REACTOR ABOARD");
    else if(st_crew_occupied_berths(g)>st_crew_capacity(chosen_ship))printf("TOO FEW CREW BERTHS");
    else if(delta<0){printf("Refund: ");print_credits((uint32_t)(-delta));}
    else {printf("Cost: ");print_credits((uint32_t)delta);}
    gotoxy(0,12);printf("Needs tech %u",(unsigned)ship->min_tech);
    gotoxy(0,13);printf("Crew berths: %u",(unsigned)st_crew_capacity(chosen_ship));
    gotoxy(0,14);printf("Cr: ");print_credits(g->credits);
    gotoxy(0,15);
    if(status==ST_TRADE_NO_FUNDS)printf(g->credits>=(uint32_t)delta?"FEES RESERVED":"NOT ENOUGH CREDITS");
    else if(status==ST_TRADE_DEBT)printf("REPAY DEBT FIRST");
    else if(!choosing && !st_game_ship_gear_fits(g,chosen_ship))printf("Some gear sold");
    st_ui_color_row(11u,ST_UI_HEADING);
    st_ui_color_row(14u,ST_UI_INFO);
    st_ui_color_row(15u,ST_UI_CAUTION);
    if(!confirm){gotoxy(0,16);printf("Select: Showroom");}
    st_ui_action_footer(confirm?ST_CTL_CONFIRM:chosen_ship==g->ship_type?ST_CTL_NONE:ST_CTL_TRADE,
                        confirm?ST_CTL_CANCEL:ST_CTL_BACK,6u);
    if(!choosing)st_draw_ship_portrait(chosen_ship);
}
