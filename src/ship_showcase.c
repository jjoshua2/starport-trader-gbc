/* Original art-first ship catalog. Gameplay quotes remain authoritative.
 * GPL-2.0-or-later. */
#pragma bank 10
#include "ui_controls.h"
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "ship_showcase.h"
#include "ui_colors.h"
#include "crew.h"
#include "cargo_quests.h"

/* Separate panel surface from the surrounding space. Slot 5 is
 * decorative on this page only (never use it as the danger role here). */
static const palette_color_t stats_panel[4]={
    RGB(3,8,13),RGB(9,16,23),RGB(18,25,28),RGB(31,29,24)
};
static void amount(uint32_t value){
    char digits[10];
    uint8_t n=0u;
    do{digits[n++]=(char)('0'+(uint8_t)(value%10UL));value/=10UL;}while(value && n<10u);
    while(n)putchar(digits[--n]);
}
void st_draw_ship_showcase(const STGame *g,uint8_t hull) ST_GAME_BANKED {
    const STShipType *s=&st_shiptypes[hull];
    int32_t delta;
    uint8_t status=st_game_ship_offer(g,hull,st_game_ship_transfer_mask(g,hull),&delta);
    uint8_t role=ST_UI_INFO;
    /* Tribbles reduce only the old base hull valuation (75% to 25%),
     * not the equipment, cargo or final transaction amount. */
    uint8_t pests=(uint8_t)(hull!=g->ship_type && st_tribbles(g)!=0u);
    const char *warning=0;
    /* Only the static art rectangle is published from ROM banks. On
     * ordinary browsing, redraw the small text areas instead of cls(). */
    fill_bkg_rect(0u,0u,20u,2u,0u);
    fill_bkg_rect(0u,10u,20u,8u,0u);
    fill_bkg_rect_attributes(0u,10u,20u,8u,0u);
    st_ui_colors_begin(1u);
    if(hull<4u)st_showcase_art_0(hull);
    else st_showcase_art_1(hull);
    gotoxy(0,0);printf(pests?"TRIBBLE CUT":"SHOWROOM");
    gotoxy(hull==9u?15u:16u,0u);printf("%u/10",(unsigned)(hull+1u));
    gotoxy(0,1);printf("%s",s->name);
    if(pests){gotoxy(12u,1u);printf("Base 25");putchar('%');}
    st_ui_color_row(0u,pests?ST_UI_CAUTION:ST_UI_HEADING);st_ui_color_row(1u,ST_UI_HEADING);
    set_bkg_palette(5u,1u,stats_panel);
    /* Three compact columns; space between them is the gutter. */
    fill_bkg_rect_attributes(0u,10u,6u,2u,5u);
    fill_bkg_rect_attributes(7u,10u,6u,2u,5u);
    fill_bkg_rect_attributes(14u,10u,6u,2u,5u);
    gotoxy(1u,10u);printf("CARGO");gotoxy(8u,10u);printf("FUEL");gotoxy(15u,10u);printf("HULL");
    gotoxy(2u,11u);printf("%u",(unsigned)s->cargo_bays);
    gotoxy(9u,11u);printf("%u",(unsigned)s->fuel_tanks);
    gotoxy(15u,11u);printf("%u",(unsigned)s->hull_strength);
    gotoxy(0,12);printf("W:%u S:%u G:%u Crew:%u",(unsigned)s->weapon_slots,
        (unsigned)s->shield_slots,(unsigned)s->gadget_slots,(unsigned)st_crew_capacity(hull));
    gotoxy(0,13);
    if(hull==g->ship_type){printf("CURRENT SHIP");role=ST_UI_GOOD;}
    else if(g->galaxy.systems[g->current].market.tech<s->min_tech){printf("NOT SOLD HERE");role=ST_UI_CAUTION;}
    else if(st_reactor_active(g)){printf("REACTOR ABOARD");role=ST_UI_CAUTION;}
    else if(st_crew_occupied_berths(g)>st_crew_capacity(hull)){printf("TOO FEW CREW BERTHS");role=ST_UI_CAUTION;}
    else{
        if(delta<0){printf("Refund: ");amount((uint32_t)(-delta));role=ST_UI_GOOD;}
        else{
            printf("Cost: ");amount((uint32_t)delta);
            if(status==ST_TRADE_DEBT)warning="REPAY DEBT FIRST";
            else if(status==ST_TRADE_NO_FUNDS)warning=g->credits>=(uint32_t)delta?"FEES RESERVED":"NOT ENOUGH CREDITS";
        }
        if(!warning && !st_game_ship_gear_fits(g,hull))warning="Some gear sold";
    }
    st_ui_color_row(13u,role);
    gotoxy(0,14);printf("Cr: ");amount(g->credits);
    if(warning){gotoxy(0,15);printf("%s",warning);st_ui_color_row(15u,ST_UI_CAUTION);}
    gotoxy(0,16);printf("Up/Dn  SEL: Details");
    st_ui_color_row(16u,ST_UI_INFO);
    st_ui_action_footer(hull==g->ship_type?ST_CTL_NONE:ST_CTL_TRADE,ST_CTL_BACK,0x80u);
}
