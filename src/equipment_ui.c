/* Native equipment terminal, approved compact classic/terminal layout.
 * Exact mechanics remain in shipyard.c. GPL-2.0-or-later. */
#pragma bank 22 /* Move out of crowded gameplay bank 4; verified prior ROM has ample bank-22 space. */
#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>
#include "equipment_ui.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "flight_loop.h"
#endif
#include "yard_preview.h"
#include "ui_controls.h"
#include "ui_colors.h"
#include "ui_text_row.h"
#include "condition_gauge.h"

#define EQ_RULE 208u
#define EQ_RULE_CENTER 209u
#define EQ_SLOT_EMPTY 210u
#define EQ_SLOT_USED 211u
#define EQ_GAUGE 212u

/* Entire screen owns palettes 0..7; portrait 6 and footer 7 remain
 * separate. The selected category uses dark ink on cyan, never green. */
static const palette_color_t terminal_ink[6][4]={
    {RGB(1,4,9),RGB(5,12,19),RGB(12,22,29),RGB(31,30,25)},
    {RGB(5,11,19),RGB(10,17,24),RGB(19,26,30),RGB(31,30,25)},
    {RGB(20,29,31),RGB(12,23,29),RGB(5,11,19),RGB(1,4,9)},
    {RGB(1,4,9),RGB(8,16,11),RGB(12,26,17),RGB(17,31,21)},
    {RGB(1,4,9),RGB(18,13,3),RGB(24,19,5),RGB(31,26,12)},
    {RGB(1,4,9),RGB(18,5,6),RGB(23,8,9),RGB(31,18,19)}
};
/* Two 1-pixel rule tiles, two distinct usable slot states, all 2bpp. */
static const uint8_t chrome[4u*16u]={
    0,0,0,0,0,0,255,0,255,255,0,0,0,0,0,0,
    0,0,0,0,24,24,255,60,255,255,0,0,0,0,0,0,
    0,0,0,0,126,0,66,0,66,0,66,0,126,0,0,0,
    0,0,0,0,126,0,126,60,126,60,126,0,126,0,0,0
};
static const char *const effects[]={
    "+5 cargo bays","Engineer +3","Pilot +3","Fighter +3","Pilot +2","18 fuel capacity"
};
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
static void color(uint8_t x,uint8_t y,uint8_t w,uint8_t role){
    fill_bkg_rect_attributes(x,y,w,1u,role);
    VBK_REG=VBK_TILES;
}
static void publish(uint8_t y,uint8_t x,const uint8_t *row){
    set_bkg_tiles(x,y,20u-x,1u,row+x);
}
static void label(uint8_t y,uint8_t x,const char *s){
    uint8_t row[20]={0};
    st_text_append(row,x,s);
    publish(y,x,row);
}
static void right(uint8_t *row,uint8_t x,const char *s,uint32_t value){
    uint8_t digits[20],n,i;
    st_text_append(row,x,s);
    n=st_text_u32(digits,0u,value);
    for(i=0;i<n;i++)row[20u-n+i]=digits[i];
}
static void number(uint8_t y,uint8_t x,const char *s,uint32_t value){
    uint8_t row[20]={0};
    right(row,x,s,value);
    publish(y,x,row);
}
static void fraction(uint8_t *row,uint16_t value,uint16_t cap){
    uint8_t digits[20],n,i;
    n=st_text_u16(digits,0u,value);
    digits[n++]='/'-' ';
    n=st_text_u16(digits,n,cap);
    for(i=0;i<n;i++)row[20u-n+i]=digits[i];
}
static void effect(uint8_t cat,uint8_t item){
    if(cat==ST_EQUIP_WEAPON)number(5u,5u,"Laser power:",st_weapons[item].power);
    else if(cat==ST_EQUIP_SHIELD)number(5u,5u,"Shield max:",st_shields[item].power);
#ifdef ST_ACHIEVEMENT_REVIEW
    else if(item>=F_SURVEY)label(5u,5u,item==F_SURVEY?"Deep scan":item==F_CRADLE?"Rescue / -2 bay":"Relay salvage");
    else if(item==ST_GADGET_SMUGGLER)label(5u,5u,"+2 hidden bays");
#endif
    else label(5u,5u,item==ST_GADGET_FUEL_COMPACTOR?"Fuel cap: 18":effects[item]);
}
static void tabs(uint8_t cat){
    static const uint8_t starts[]={0u,7u,14u},widths[]={6u,6u,6u};
    color(0u,2u,20u,0u);
    color(starts[cat],2u,widths[cat],2u);
}
static void divider(uint8_t y){
    uint8_t row[20],i;
    for(i=0u;i<20u;i++)row[i]=EQ_RULE;
    row[9u]=EQ_RULE_CENTER;row[10u]=EQ_RULE_CENTER;
    publish(y,0u,row);
}
static void begin(const STGame *g,uint8_t selling,uint8_t confirm){
    uint8_t row[20]={0};
    VBK_REG=VBK_TILES;
    set_bkg_palette(0u,6u,terminal_ink[0]);
    set_bkg_data(EQ_RULE,4u,chrome);
    st_yard_load_meter();
    if(selling)set_bkg_data(EQ_GAUGE,9u,st_gauge_patterns);
    st_ui_colors_claim();
    /* Longest world name is ten glyphs; the two fields do not touch. */
    st_text_append(row,0u,st_system_names[g->current]);
    st_text_append(row,selling?11u:12u,selling?"SELL GEAR":"BUY GEAR");
    publish(0u,0u,row);color(0u,0u,20u,1u);
    label(1u,0u,confirm?(selling?"SALE QUOTE":"PURCHASE QUOTE"):"Select: Fitted gear");
    label(2u,0u,"Laser  Shield Gadget");
    color(0u,4u,20u,1u);
    divider(9u);divider(13u);
    number(10u,0u,"Credits:",g->credits);
}
static void index_row(uint8_t selling,uint8_t index,uint8_t count){
    uint8_t row[20]={0};
    st_text_append(row,0u,selling?"Slot":"Catalog");
    fraction(row,index+1u,count);
    publish(3u,0u,row);
}
static void status_line(uint8_t status,const char *override){
    const char *s=override;
    if(!s){
        if(status==ST_TRADE_NO_FUNDS)s="NOT ENOUGH CREDITS";
        else if(status==ST_TRADE_NO_SPACE)s="CARGO TOO FULL";
        else if(status==ST_TRADE_NO_SLOT)s="NO EQUIPMENT SLOTS";
        else if(status==ST_TRADE_DEBT)s="REPAY DEBT FIRST";
        else if(status==ST_TRADE_UNAVAILABLE)s="NOT SOLD HERE";
        else s="";
    }
    label(15u,0u,s);
    color(0u,15u,20u,*s?4u:0u);
}
static void buy_slots(const STGame *g,uint8_t cat){
    uint8_t row[20]={0},i,free=0u,cap=capacity(g,cat);
    uint16_t total=0u;
    const int8_t *slots=items(g,cat);
    st_text_append(row,0u,"Free slots:");
    for(i=0u;i<cap;i++){
        if(slots[i]<0){free++;row[12u+i]=EQ_SLOT_EMPTY;}
        else{
            row[12u+i]=EQ_SLOT_USED;
            if(cat==ST_EQUIP_WEAPON)total+=st_weapons[(uint8_t)slots[i]].power;
            else if(cat==ST_EQUIP_SHIELD)total+=st_shields[(uint8_t)slots[i]].power;
        }
    }
    fraction(row,free,cap);
    publish(11u,0u,row);
    color(0u,11u,20u,free?0u:4u);
    color(12u,11u,3u,0u);
    if(cat==ST_EQUIP_WEAPON)number(12u,0u,"Fitted power:",total);
    else if(cat==ST_EQUIP_SHIELD)number(12u,0u,"Fitted max:",total);
    else label(12u,0u,"");
}
static void shield_condition(uint16_t value,uint16_t cap){
    uint8_t row[20]={0},pct=cap?(uint8_t)(((uint32_t)value*100u)/cap):0u;
    uint8_t role=st_gauge_band(value,cap);
    role=role==ST_GAUGE_RED?5u:role==ST_GAUGE_YELLOW?4u:role==ST_GAUGE_GREEN?3u:0u;
    st_text_append(row,5u,"Charge:");fraction(row,value,cap);publish(6u,5u,row);
    label(7u,5u,"Condition");
    memset(row,0,sizeof(row));st_text_u16(row,11u,pct);
    row[11u+(pct>=100u?3u:pct>=10u?2u:1u)]='%' - ' ';
    publish(8u,5u,row);
    st_gauge_map(5u,8u,EQ_GAUGE,value,cap);
    color(5u,7u,15u,role);color(5u,8u,15u,role);
}
/* Partial browsing never reloads the frame, gauges, credits or fixed
 * controls. Only the item portrait data and changed text are published. */
void st_draw_equipment_buy(const STGame *g,uint8_t cat,uint8_t cursor,uint8_t confirm,uint8_t feedback,uint8_t partial) ST_GAME_BANKED {
    uint8_t item=ST_SHOP_ITEM(cat,cursor);
    uint8_t status=st_game_equipment_buy_status(g,cat,item);
    uint32_t cost=price(cat,item)*(uint32_t)(100u-g->trader_skill)/100u;
    if(!partial)begin(g,0u,confirm);
    if(partial!=1u){tabs(cat);buy_slots(g,cat);}
    index_row(0u,cursor,cat==ST_EQUIP_WEAPON?ST_BUYABLE_WEAPONS:cat==ST_EQUIP_SHIELD?ST_BUYABLE_SHIELDS:ST_GADGET_OFFERS(g));
#ifdef ST_ACHIEVEMENT_REVIEW
    if(cat==ST_EQUIP_GADGET && item==ST_GADGET_SMUGGLER)
        label(12u,0u,"Hide 1-2 units: 95%");
    else
#endif
    if(cat==ST_EQUIP_GADGET){
        if(status==ST_TRADE_OK)number(12u,0u,"After:",g->credits-cost);
        else label(12u,0u,"");
    }
    label(4u,0u,name(cat,item));
    effect(cat,item);
    number(6u,5u,"Cost:",cost);
    number(7u,5u,"Needs tech:",tech(cat,item));
    if(!partial)number(8u,5u,"Local tech:",g->galaxy.systems[g->current].market.tech);
    label(14u,0u,feedback==ST_TRADE_OK?"DONE":confirm?"Confirm purchase?":status==ST_TRADE_OK?"Review purchase":"");
    color(0u,14u,20u,feedback==ST_TRADE_OK?3u:0u);
#ifdef ST_ACHIEVEMENT_REVIEW
    if(cat==ST_EQUIP_GADGET && item==ST_GADGET_SMUGGLER && status==ST_TRADE_UNAVAILABLE &&
       !st_game_has_gadget(g,item))status_line(status,"ANARCHY TECH 5");
    else
#endif
    if(status==ST_TRADE_NO_FUNDS && g->credits>=cost)status_line(status,"FEES RESERVED");
    else status_line(status,cat==ST_EQUIP_GADGET && item!=ST_GADGET_EXTRA_BAYS && st_game_has_gadget(g,item)?"ALREADY INSTALLED":0);
    st_yard_gear_panel(g,cat,item,ST_SLOTS,status);
#ifdef ST_ACHIEVEMENT_REVIEW
    if(!confirm)label(16u,0u,status==ST_TRADE_NO_SLOT && st_swap_next(ST_SLOTS-1u,1u)<ST_SLOTS?
        "START: Trade in":"L/R Type  U/D Item");
#else
    if(!partial && !confirm)label(16u,0u,"L/R Type  U/D Item");
#endif
    st_ui_equipment_panel(cat,item,(uint8_t)!partial);
    st_ui_action_footer(status==ST_TRADE_OK?(confirm?ST_CTL_CONFIRM:ST_CTL_SELECT):
        !confirm && st_equipment_manage_slot(g,cat,status)<ST_SLOTS?ST_CTL_MANAGE:ST_CTL_NONE,
        confirm?ST_CTL_CANCEL:ST_CTL_BACK,7u);
}
void st_draw_equipment_sell(const STGame *g,uint8_t cat,uint8_t slot,uint8_t confirm,uint8_t feedback,uint8_t partial) ST_GAME_BANKED {
    uint8_t cap=capacity(g,cat);
    int8_t owned=items(g,cat)[slot];
    uint32_t refund;
    uint8_t status=st_game_equipment_sell_quote(g,cat,slot,&refund);
    uint8_t valid=slot<cap && owned>=0;
    if(!partial)begin(g,1u,confirm);
    tabs(cat);index_row(1u,slot,ST_SLOTS);
    label(4u,0u,slot>=cap?"(not available)":owned<0?"(empty slot)":name(cat,(uint8_t)owned));
    if(valid)effect(cat,(uint8_t)owned);
    else label(5u,5u,"");
    /* Restore the former gauge attributes and cells when leaving shields. */
    color(5u,7u,15u,0u);color(5u,8u,15u,0u);
    if(valid && cat==ST_EQUIP_SHIELD)shield_condition(g->shield_strength[slot],st_shields[(uint8_t)owned].power);
    else{label(6u,5u,"");label(7u,5u,"");label(8u,5u,"");}
    if(status==ST_TRADE_OK){
        number(11u,0u,"Refund:",refund);number(12u,0u,"After:",g->credits+refund);
        color(0u,11u,20u,3u);color(0u,12u,20u,1u);
    }else{
        label(11u,0u,"");label(12u,0u,"");
        color(0u,11u,20u,0u);color(0u,12u,20u,0u);
    }
    label(14u,0u,feedback==ST_TRADE_OK?"DONE":confirm?"Confirm sale?":status==ST_TRADE_OK?"Review sale":"");
    color(0u,14u,20u,feedback==ST_TRADE_OK?3u:0u);
    status_line(status==ST_TRADE_NO_SPACE?status:ST_TRADE_OK,0);
    st_yard_gear_panel(g,cat,(uint8_t)owned,slot,status);
    if(!partial && !confirm)label(16u,0u,"L/R Type  U/D Slot");
    st_ui_equipment_panel(cat,slot>=cap?254u:owned<0?255u:(uint8_t)owned,(uint8_t)!partial);
    st_ui_action_footer(status==ST_TRADE_OK?(confirm?ST_CTL_CONFIRM:ST_CTL_SELECT):ST_CTL_NONE,confirm?ST_CTL_CANCEL:ST_CTL_BACK,7u);
}
