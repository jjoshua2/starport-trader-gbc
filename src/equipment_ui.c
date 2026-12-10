/* Native equipment shop and read-only comparisons. GPL-2.0-or-later. */
#pragma bank 4
#include "ui_controls.h"
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "equipment_ui.h"
#include "ui_colors.h"

static const char *const categories[]={"LASERS","SHIELDS","GADGETS"};
static const char *const effects[]={
    "+5 cargo bays","Engineer +3","Pilot +3","Fighter +3","Pilot +2","Fuel cap: 18"
};
static void amount(uint32_t value){
    char digits[11];
    uint8_t n=0u;
    do{digits[n++]=(char)('0'+value%10UL);value/=10UL;}while(value);
    while(n)putchar(digits[--n]);
}
static uint8_t capacity(const STGame *g,uint8_t cat){
    const STShipType *ship=&st_shiptypes[g->ship_type];
    return cat==ST_EQUIP_WEAPON?ship->weapon_slots:cat==ST_EQUIP_SHIELD?ship->shield_slots:ship->gadget_slots;
}
static const int8_t *items(const STGame *g,uint8_t cat){
    return cat==ST_EQUIP_WEAPON?g->weapon:cat==ST_EQUIP_SHIELD?g->shield:g->gadget;
}
static const char *name(uint8_t cat,uint8_t item){
    return cat==ST_EQUIP_WEAPON?st_weapons[item].name:cat==ST_EQUIP_SHIELD?st_shields[item].name:st_gadgets[item].name;
}
static uint32_t price(uint8_t cat,uint8_t item){
    return cat==ST_EQUIP_WEAPON?st_weapons[item].price:cat==ST_EQUIP_SHIELD?st_shields[item].price:st_gadgets[item].price;
}
static uint8_t tech(uint8_t cat,uint8_t item){
    return cat==ST_EQUIP_WEAPON?st_weapons[item].min_tech:cat==ST_EQUIP_SHIELD?st_shields[item].min_tech:st_gadgets[item].min_tech;
}
static void effect(uint8_t cat,uint8_t item){
    if(cat==ST_EQUIP_WEAPON)printf("Laser power: %u",(unsigned)st_weapons[item].power);
    else if(cat==ST_EQUIP_SHIELD)printf("Shield max: %u",(unsigned)st_shields[item].power);
    else printf("%s",effects[item]);
}
static void issue(uint8_t status){
    gotoxy(0,15);
    if(status==ST_TRADE_NO_FUNDS)printf("NOT ENOUGH CREDITS");
    else if(status==ST_TRADE_NO_SPACE)printf("CARGO TOO FULL");
    else if(status==ST_TRADE_NO_SLOT)printf("NO EQUIPMENT SLOTS");
    else if(status==ST_TRADE_DEBT)printf("REPAY DEBT FIRST");
    else if(status==ST_TRADE_UNAVAILABLE)printf("NOT SOLD HERE");
    if(status!=ST_TRADE_OK)st_ui_color_row(15u,ST_UI_CAUTION);
}
static void begin(uint8_t confirm,const char *title){
    st_ui_colors_begin(1u);
    if(!confirm){gotoxy(0,2);printf("SEL: FITTED GEAR");}
    gotoxy(0,3);printf("%s",title);
    st_ui_color_row(3u,ST_UI_HEADING);
    st_ui_color_row(17u,ST_UI_HEADING);
}
/* partial=1 item-only, partial=2 category change. Static title, credits,
 * controls and unchanged fitted totals remain on screen. */
/* Preserve palette 6 on the portrait while accenting numeric text. */
static void detail_color(uint8_t row,uint8_t role){
    fill_bkg_rect_attributes(5u,row,15u,1u,role);
    VBK_REG=VBK_TILES;
}
static void clear_feedback(void){
    fill_bkg_rect(0u,14u,20u,2u,0u);
    fill_bkg_rect_attributes(0u,14u,20u,2u,0u);
    VBK_REG=VBK_TILES;
}
void st_draw_equipment_buy(const STGame *g,uint8_t cat,uint8_t item,uint8_t confirm,uint8_t feedback,uint8_t partial) ST_GAME_BANKED {
    uint8_t i,cap=capacity(g,cat),free=0u,status=st_game_equipment_buy_status(g,cat,item);
    uint16_t total=0u;
    const int8_t *slots=items(g,cat);
    if(!partial)begin(confirm,"EQUIPMENT BUY");
    else{
        fill_bkg_rect(0u,4u,20u,1u,0u);
        fill_bkg_rect(0u,6u,20u,1u,0u);
        fill_bkg_rect(5u,7u,15u,2u,0u);
        fill_bkg_rect(0u,12u,20u,1u,0u);
        if(partial==2u){
            fill_bkg_rect(5u,10u,15u,1u,0u);
            fill_bkg_rect(0u,13u,20u,1u,0u);
        }
        clear_feedback();
        fill_bkg_rect(0u,17u,20u,1u,0u);
    }
    gotoxy(0,4);printf("%s %u/%u",categories[cat],(unsigned)(item+1u),
        (unsigned)(cat==ST_EQUIP_WEAPON?ST_BUYABLE_WEAPONS:cat==ST_EQUIP_SHIELD?ST_BUYABLE_SHIELDS:ST_BUYABLE_GADGETS));
    gotoxy(0,6);printf("%s",name(cat,item));
    gotoxy(5,7);effect(cat,item);
    gotoxy(5,8);printf("Cost: ");amount(price(cat,item)*(uint32_t)(100u-g->trader_skill)/100u);
    if(!partial){
        gotoxy(0,11);printf("Credits: ");amount(g->credits);
        gotoxy(5,9);printf("Tech level: %u",(unsigned)g->galaxy.systems[g->current].market.tech);
    }
    if(partial!=1u){
        for(i=0u;i<cap;i++){
            if(slots[i]<0)free++;
            else if(cat==ST_EQUIP_WEAPON)total+=st_weapons[(uint8_t)slots[i]].power;
            else if(cat==ST_EQUIP_SHIELD)total+=st_shields[(uint8_t)slots[i]].power;
        }
        gotoxy(5,10);printf("Free slots: %u/%u",(unsigned)free,(unsigned)cap);
        detail_color(10u,free?ST_UI_GOOD:ST_UI_CAUTION);
        gotoxy(0,13);
        if(cat==ST_EQUIP_WEAPON)printf("Fitted power: %u",(unsigned)total);
        else if(cat==ST_EQUIP_SHIELD)printf("Fitted max: %u",(unsigned)total);
    }
    gotoxy(0,12);printf("Needs tech: %u",(unsigned)tech(cat,item));
    if(feedback==ST_TRADE_OK){gotoxy(0,14);printf("DONE");st_ui_color_row(14u,ST_UI_GOOD);}
    if(cat==ST_EQUIP_GADGET && item!=ST_GADGET_EXTRA_BAYS && st_game_has_gadget(g,item)){
        gotoxy(0,15);printf("ALREADY INSTALLED");st_ui_color_row(15u,ST_UI_CAUTION);
    }else if(status!=ST_TRADE_OK)issue(status);
    if(!partial){
        gotoxy(0,16);printf(confirm?"A: CONFIRM BUY":"LR: TYPE UP/DN: ITEM");
        detail_color(8u,ST_UI_INFO);
    }
    st_ui_equipment_panel(cat,item);
    st_ui_action_footer(status==ST_TRADE_OK?(confirm?ST_CTL_CONFIRM:ST_CTL_SELECT):ST_CTL_NONE,
        confirm?ST_CTL_CANCEL:ST_CTL_BACK,7u);
}
void st_draw_equipment_sell(const STGame *g,uint8_t cat,uint8_t slot,uint8_t confirm,uint8_t feedback,uint8_t partial) ST_GAME_BANKED {
    uint8_t cap=capacity(g,cat);
    int8_t owned=items(g,cat)[slot];
    uint32_t refund;
    uint8_t status=st_game_equipment_sell_quote(g,cat,slot,&refund);
    if(!partial)begin(confirm,"EQUIPMENT SELL");
    else{
        fill_bkg_rect(0u,4u,20u,1u,0u);
        fill_bkg_rect(0u,6u,20u,1u,0u);
        fill_bkg_rect(5u,7u,15u,1u,0u);
        fill_bkg_rect(5u,9u,15u,2u,0u);
        fill_bkg_rect(0u,11u,20u,1u,0u);
        fill_bkg_rect_attributes(5u,9u,15u,2u,0u);
        VBK_REG=VBK_TILES;
        clear_feedback();
        fill_bkg_rect(0u,17u,20u,1u,0u);
    }
    gotoxy(0,4);printf("%s SLOT %u",categories[cat],(unsigned)(slot+1u));
    gotoxy(0,6);
    if(slot>=cap)printf("(not available)");
    else if(owned<0)printf("(empty slot)");
    else{
        printf("%s",name(cat,(uint8_t)owned));
        gotoxy(5,7);effect(cat,(uint8_t)owned);
    }
    if(!partial){gotoxy(5,8);printf("Cr: ");amount(g->credits);}
    if(status==ST_TRADE_OK){
        gotoxy(5,9);printf("Refund: ");amount(refund);
        gotoxy(5,10);printf("After: ");amount(g->credits+refund);
        detail_color(9u,ST_UI_GOOD);
        detail_color(10u,ST_UI_INFO);
        if(cat==ST_EQUIP_SHIELD){
            gotoxy(0,11);printf("Charge: %u/%u",(unsigned)g->shield_strength[slot],(unsigned)st_shields[(uint8_t)owned].power);
        }else if(cat==ST_EQUIP_GADGET && owned==ST_GADGET_FUEL_COMPACTOR){
            gotoxy(0,11);printf("Fuel cap becomes %u",(unsigned)st_shiptypes[g->ship_type].fuel_tanks);
        }
    }
    if(feedback==ST_TRADE_OK){gotoxy(0,14);printf("DONE");st_ui_color_row(14u,ST_UI_GOOD);}
    if(status==ST_TRADE_NO_SPACE)issue(status);
    if(!partial){gotoxy(0,16);printf(confirm?"A: CONFIRM SELL":"LR: TYPE UP/DN: SLOT");}
    st_ui_equipment_panel(cat,slot>=cap?254u:owned<0?255u:(uint8_t)owned);
    st_ui_action_footer(status==ST_TRADE_OK?(confirm?ST_CTL_CONFIRM:ST_CTL_SELECT):ST_CTL_NONE,
        confirm?ST_CTL_CANCEL:ST_CTL_BACK,7u);
}
