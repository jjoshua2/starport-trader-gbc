/* Original native GBC transaction and preference cards. GPL-2.0-or-later */
#pragma bank 83
#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>
#include "flight_loop.h"
#include "loop_rules.h"
#include "ui_text_row.h"
#include "ui_controls.h"
#include "ui_colors.h"
#include "trade_render.h"

#define NIGHT RGB(1,3,8)
enum { BODY, BAR, GOLD, GAIN, LOSS, DIM };
static const palette_color_t colors[]={
    NIGHT,0,0,RGB(28,30,31), RGB(3,10,17),0,0,RGB(29,31,31),
    NIGHT,0,0,RGB(31,25,10), NIGHT,0,0,RGB(10,31,24),
    NIGHT,0,0,RGB(31,14,11), NIGHT,0,0,RGB(15,21,27)
};
static void put(uint8_t y,const uint8_t *row,uint8_t ink){
    fill_bkg_rect_attributes(0u,y,20u,1u,ink);
    VBK_REG=VBK_TILES;
    set_bkg_tiles(0u,y,20u,1u,row);
}
static void line(uint8_t y,const char *s,uint8_t ink){
    uint8_t row[20]={0};
    st_text_append(row,0u,s);put(y,row,ink);
}
static void right(uint8_t *row,uint32_t value){
    uint8_t digits[20],n=st_text_u32(digits,0u,value);
    memcpy(row+20u-n,digits,n);
}
static void number(uint8_t y,const char *s,uint32_t value,uint8_t ink){
    uint8_t row[20]={0};
    st_text_append(row,0u,s);right(row,value);put(y,row,ink);
}
static void ledger(void){
    const STGame *g=&st_main_game;
    STBulkQuote q;
    uint8_t i,y=5u,ids[ST_GOODS],loss;
    uint32_t room=ST_MAX_CREDITS-g->credits;
    st_bulk_quote(g,&q);
    line(0u,"  SELL ALL / REVIEW",BAR);
    number(1u,"Proceeds",q.proceeds,BODY);
    loss=q.proceeds<q.basis;
    number(2u,loss?"Net loss":"Net profit",loss?q.basis-q.proceeds:q.proceeds-q.basis,loss?LOSS:GAIN);
    number(3u,"Cash after",g->credits+q.proceeds,BODY);
    line(4u," GOODS      QTY   CR",BAR);
    for(i=0u;i<ST_GOODS;i++)if(g->cargo[i]){
        uint8_t row[20]={0},ink=BODY;
        uint32_t paid=(uint32_t)g->cargo[i]*g->sell_price[i];
        ids[y-5u]=i;
        st_text_append(row,1u,i==ST_GOOD_CRYSTALS?"Crystals":st_goods[i].name);
        st_text_u16(row,12u,g->cargo[i]);
        if(g->sell_price[i]){
            if(paid>room)paid=room;
            right(row,paid);room-=paid;
            if(paid<g->cost_basis[i])ink=LOSS;
        }else{ink=GOLD;st_text_append(row,16u,"KEEP");}
        put(y++,row,ink);
    }
    if(q.capped)line(15u,"Credit cap reached!",LOSS);
    else if(q.kept)line(15u,"KEEP = no local bid",GOLD);
    if(q.losses)number(16u,"Losing stacks",q.losses,LOSS);
    else number(16u,"Units sold",q.units,GAIN);
    st_draw_ledger_icons(ids,y-5u);
    st_ui_action_footer(ST_CTL_SELL,ST_CTL_CANCEL,7u);
}
static const char *item_name(uint8_t cat,uint8_t id){
    if(cat==ST_EQUIP_WEAPON)return st_weapons[id].name;
    if(cat==ST_EQUIP_SHIELD)return st_shields[id].name;
    return st_gadgets[id].name;
}
static void swap(void){
    uint8_t cat=st_main_gear_category,item=ST_SHOP_ITEM(cat,st_main_gear_item);
    STSwapQuote q;
    uint8_t status=st_exchange(&st_main_game,cat,st_swap_slot,item,&q,0u);
    line(0u," EQUIPMENT TRADE-IN",BAR);
    line(2u," Returning",GOLD);
    line(3u,item_name(cat,q.old),BODY);
    number(5u,"     Refund",q.refund,GAIN);
    if(status==ST_TRADE_OK){
        number(6u,"     Price",q.cost,BODY);
        number(8u,"     Left",q.cash,GAIN);
    }
    st_ui_equipment_panel(cat,item,1u);
    line(10u," Installing",GOLD);
    line(11u,item_name(cat,item),BODY);
    if(status!=ST_TRADE_OK)
        line(13u,status==ST_TRADE_DEBT?"Pay off debt first":status==ST_TRADE_NO_FUNDS?"Not enough spendable":"Cannot exchange",LOSS);
    else if(q.fuel<st_main_game.fuel)number(13u,"Fuel left",q.fuel,LOSS);
    else line(13u,"Confirm both steps?",GAIN);
    if(st_swap_next(st_swap_slot,1u)!=st_swap_slot)line(15u,"Up/Down: Change gear",BAR);
    st_ui_action_footer(status==ST_TRADE_OK?ST_CTL_TRADE:ST_CTL_NONE,ST_CTL_CANCEL,7u);
}
static void quick(void){
    uint8_t pos=st_quick_row,bits=st_quick_choices;
    line(0u,"     QUICK PLAY",BAR);
    line(2u,pos?"  Apply preset":"> Apply preset",pos?BODY:BAR);
    line(4u,"  Auto fuel + repair",GAIN);
    line(5u,"  Pass safe contacts",GAIN);
    line(6u,"  Auto combat",GAIN);
    line(7u,"  Balanced stops",GAIN);
    line(8u,"  Short return trips",GAIN);
    line(9u,"  Sell full stacks",GAIN);
    line(11u," CUSTOMIZE",GOLD);
    line(12u,bits&ST_LOOP_SHORT?"  Repeat visits Fast":"  Repeat visits Full",pos==1u?BAR:BODY);
    line(13u,bits&ST_LOOP_SINGLE?"  Sell amount    One":"  Sell amount    Max",pos==2u?BAR:BODY);
    if(pos)set_bkg_tile_xy(0u,11u+pos,'>'-' ');
    line(15u,"Up/Down: Choose",DIM);
    line(16u,"Change any time",DIM);
    st_ui_action_footer(pos?ST_CTL_CHANGE:ST_CTL_CONFIRM,ST_CTL_BACK,7u);
}
void st_loop_draw(void) ST_MAIN_BANKED {
    st_ui_clear_screen();st_ui_colors_claim();
    set_bkg_palette(0u,6u,colors);
    if(st_main_page==PAGE_QUICK)quick();
    else if(st_main_page==PAGE_SWAP)swap();
    else ledger();
}
