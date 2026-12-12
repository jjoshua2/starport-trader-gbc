/* Banked ship selection and transfer confirmation UI. GPL-2.0-or-later. */
#ifdef __SDCC
#pragma bank 15
#endif
#include "ui_controls.h"
#include <gbdk/console.h>
#include <stdio.h>
#include "shipyard_ui.h"
#include "crew.h"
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


void st_draw_ship_offer(const STGame *g,uint8_t chosen_ship,uint8_t confirm,uint8_t ship_keep) ST_GAME_BANKED {
    uint8_t i;
        const STShipType *ship=&st_shiptypes[chosen_ship];
        uint8_t owned=st_game_ship_transfer_mask(g,g->ship_type);
        uint8_t choosing=(uint8_t)(confirm && owned);
        uint8_t pests=(uint8_t)(chosen_ship!=g->ship_type && st_tribbles(g)!=0u);
        uint8_t keep=choosing?ship_keep:st_game_ship_transfer_mask(g,chosen_ship);
        int32_t delta;
        uint8_t status=st_game_ship_offer(g,chosen_ship,keep,&delta);
        gotoxy(0,3);printf("SHIP %u / 10",(unsigned)(chosen_ship+1u));
        gotoxy(0,4);printf("%s",ship->name);
        /* Row 5 has twelve text cells before the optional hull art. */
        if(pests){gotoxy(12u,3u);printf("TRIBBLES");gotoxy(0,5);printf("Hull base25");putchar('%');}
        if(choosing){
            static const char *const rare[]={"Laser","Shield","Compactor"};
            for(i=0u;i<3u;i++)if(owned&(1u<<i)){
                gotoxy(0,(uint8_t)(6u+i));printf("%s: %s",rare[i],ship_keep&(1u<<i)?"KEEP":"SELL");
            }
            gotoxy(0,9);printf("L/R: change gear");
            if(!st_game_ship_gear_fits(g,chosen_ship)){gotoxy(0,10);printf("No slot = sold");}
        }else{
            gotoxy(0,6);printf("Cargo %u",(unsigned)ship->cargo_bays);
            gotoxy(0,7);printf("Fuel %u",(unsigned)ship->fuel_tanks);
            gotoxy(0,8);printf("Hull %u",(unsigned)ship->hull_strength);
            gotoxy(0,9);printf("Cr/fuel %u",(unsigned)ship->fuel_cost);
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
        gotoxy(0,16);
        if(confirm)printf("A: CONFIRM TRADE");
        else printf("SEL: SHOWROOM");
        st_ui_action_footer(confirm?ST_CTL_CONFIRM:ST_CTL_SELECT,confirm?ST_CTL_CANCEL:ST_CTL_BACK,6u);
        if(!choosing)st_draw_ship_portrait(chosen_ship);
}
