/* Optional observed cargo-profit terminal; no quotes, RNG or saves change.
 * GPL-2.0-or-later. */
#ifdef __SDCC
#pragma bank 25
#endif
#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>
#include "market_profit_ui.h"
#include "market_profit_math.h"
#include "market_profit_tiles.h"
#include "ui_text_row.h"
#include "trade_screen.h"
#include "trade_render.h"
#include "ui_colors.h"
#include "ui_controls.h"
#include "bank_rules.h"

#define MILD 192u
#define GAUGE 213u
#define TAB 236u
/* Existing colored commodity palettes stay at 2..6. Foreground index
 * 2 is mild, index 3 strong; all share the existing icon background. */
static const palette_color_t body[4]={RGB(1,4,9),RGB(8,16,24),RGB(20,29,31),RGB(31,29,22)};
static const palette_color_t gain[4]={RGB(1,4,9),RGB(8,16,11),RGB(23,27,20),RGB(17,31,21)};
static const palette_color_t loss[4]={RGB(1,4,9),RGB(18,5,6),RGB(29,21,21),RGB(31,15,15)};
static const char *const events[8]={"","War","Plague","Drought","Boredom","Cold spell","Crop failure","Labor short"};
static const char *const status_text[]={"","No local quote","None aboard","Out of stock","Repay debt first","Cargo hold full","Cargo bays reserved","Not enough credits"};
static const char *name(uint8_t good){return good==ST_GOOD_CRYSTALS?"Crystals":st_goods[good].name;}
static void publish(uint8_t y,const uint8_t *r){set_bkg_tiles(0u,y,20u,1u,r);}
static void label(uint8_t y,const char *s){
    uint8_t r[20]={0};st_text_append(r,0u,s);publish(y,r);
}
static uint8_t right(uint8_t *r,uint8_t end,uint32_t n){
    uint8_t d[20],i,k=st_text_u32(d,0u,n);
    for(i=0u;i<k;i++)r[end-k+i]=d[i];
    return end-k;
}
/* Context-row colors and recurring expenses stay stable across cursor
 * moves. Invalidate both on *every* full draw (including transactions).
 * Never retain this cache across a separate view/port or sale. */
static uint8_t published_detail_role,services_valid;
static uint32_t cached_services;
static void detail_role(uint8_t role){
    if(published_detail_role!=role){
        fill_bkg_rect_attributes(0u,15u,20u,1u,role);
        VBK_REG=VBK_TILES;
        published_detail_role=role;
    }
}
static uint32_t terminal_services(const STGame *g){
    if(!services_valid){cached_services=st_game_next_service_cost(g);services_valid=1u;}
    return cached_services;
}
static void number(uint8_t y,const char *s,uint32_t n,uint8_t color){
    uint8_t r[20]={0};st_text_append(r,0u,s);right(r,20u,n);publish(y,r);
    detail_role(color); /* All uses are the context row 15. */
}
static void paint_name(uint8_t good,uint8_t active){
    uint8_t r[20]={0};
    if(active){
        /* Resident selected alphabet: no pattern uploads, and no
         * transient repaint of the former row with the new name. */
        set_bkg_tiles(1u,4u+good,8u,1u,profit_selected_map[good]);
    }else{
        st_text_append(r,0u,name(good));
        set_bkg_tiles(1u,4u+good,8u,1u,r);
    }
}
static uint8_t published_action;
static void terminal_action(uint8_t action){
    if(published_action==action)return;
    if(published_action==255u)st_ui_action_footer(action,ST_CTL_BACK,0x80u);
    else{
        /* The unchanged Back label, palette 0 and graphical keycap
         * patterns were published on this full page. Only A's exact
         * eight-cell span can change with the selected commodity. */
        uint8_t r[20]={0};
        if(action){r[0]=ST_CTL_A_TILE;st_text_append(r,2u,action==ST_CTL_BUY?"Buy":"Sell");}
        set_bkg_tiles(0u,17u,8u,1u,r);
    }
    published_action=action;
}
static void paint_good(const STGame *g,uint8_t good){
    uint8_t r[20]={0},start=14u,i;
    STMarketMargin m=st_market_margin(g->cargo[good],g->sell_price[good],g->cost_basis[good]);
    st_text_append(r,1u,name(good));
    if(g->sell_price[good])right(r,14u,g->sell_price[good]);
    else st_text_append(r,11u,"---");
    if(!m.known)st_text_append(r,17u,"---");
    else if(!m.sign)right(r,20u,0u);
    else{
        if(!m.unit){start=17u;st_text_append(r,18u,"<1");}
        else start=right(r,20u,m.unit)-1u;
        r[start]=(m.sign>0?'+':'-')-' ';
        if(!m.strong)for(i=start;i<20u;i++){
            uint8_t ch=r[i];
            r[i]=MILD+(ch>='0'-' '&&ch<='9'-' '?ch-('0'-' '):ch=='+'-' '?10u:ch=='-'-' '?11u:12u);
        }
    }
    publish(4u+good,r);
    if(st_trade_local_event(g,good,1u))fill_bkg_rect_attributes(9u,4u+good,5u,1u,7u);
    if(m.sign)fill_bkg_rect_attributes(14u,4u+good,6u,1u,m.sign>0?1u:7u);
    VBK_REG=VBK_TILES;
}
static void detail(const STGame *g,uint8_t good){
    uint8_t r[20]={0},n,status=st_trade_screen_status(g,good,1u);
    uint8_t event=st_trade_local_event(g,good,1u);
    uint16_t owned=g->cargo[good],price=g->sell_price[good];
    uint32_t interest=0u;
    if(owned){
        uint32_t paid=g->cost_basis[good]/owned;
        n=st_text_append(r,0u,paid*owned!=g->cost_basis[good]?"Paid~:":"Paid: ");
        st_text_u32(r,n,paid);
        st_text_append(r,12u,"Held:");
        right(r,20u,owned);
    }else st_text_append(r,0u,name(good));
    publish(14u,r);
    if(status!=ST_MARKET_READY){
        label(15u,status_text[status]);
        detail_role(7u);
    }else if((uint32_t)owned*price>ST_MAX_CREDITS-g->credits){
        label(15u,"Credit cap applies");
        detail_role(7u);
    }else if(event){
        label(15u,events[event]);detail_role(7u);
    }else if(g->debt>ST_BANK_MAX_DEBT_FOR_TRAVEL){
        label(15u,"Warp debt blocked");detail_role(7u);
    }else{
        uint32_t services=terminal_services(g);
        if(g->debt){interest=g->debt/10u;if(!interest)interest=1u;}
        if(interest)number(15u,"Base warp:",services+interest,0u);
        else if(services)number(15u,"Crew/cover:",services,0u);
        else {
            STMarketMargin m=st_market_margin(owned,price,g->cost_basis[good]);
            number(15u,m.sign<0?"Loss:":"Gain:",m.total,m.sign<0?7u:m.sign>0?1u:0u);
        }
    }
    VBK_REG=VBK_TILES;
    terminal_action(status==ST_MARKET_READY?ST_CTL_SELL:ST_CTL_NONE);
}
static void terminal_header(const STGame *g,uint8_t selling,uint8_t profit,uint8_t resident){
    uint8_t r[20]={0},i,n,fill,step,cap=st_game_cargo_bays(g),used=(uint8_t)st_game_hold(g);
    VBK_REG=VBK_TILES;
    set_bkg_palette(0u,1u,body);set_bkg_palette(1u,1u,gain);set_bkg_palette(7u,1u,loss);
    st_ui_colors_claim();
    if(profit)set_bkg_data(MILD,13u,profit_mild);
    if(!resident){
        set_bkg_data(ST_MARKET_SELECTED_BASE,ST_MARKET_SELECTED_COUNT,profit_selected_glyphs);
        set_bkg_data(GAUGE,9u,profit_gauge);
    }
    published_action=published_detail_role=255u; /* Full page owns both. */
    services_valid=0u;
    if(selling)set_bkg_data(TAB,6u,profit_tab);
    else set_bkg_data(TAB,5u,profit_buy_tab);
    st_text_append(r,0u,"MARKET H:");
    fill=!cap?0u:used>=cap?40u:(uint8_t)((uint16_t)used*40u/cap);
    for(i=0u;i<5u;i++){step=fill>=8u?8u:fill;r[9u+i]=GAUGE+step;fill-=step;}
    n=st_text_u16(r,15u,used);r[n++]='/'-' ';st_text_u16(r,n,cap);publish(0u,r);
    memset(r,0,sizeof(r));st_text_append(r,0u,st_system_names[g->current]);
    st_text_append(r,13u,profit?"VS PAID":" PRICES");publish(1u,r);
    memset(r,0,sizeof(r));
    if(selling){
        st_text_append(r,0u,"BUY");
        for(i=0u;i<6u;i++)r[3u+i]=TAB+i;
    }else{
        for(i=0u;i<5u;i++)r[i]=TAB+i;
        st_text_append(r,5u,"SELL");
    }
    st_text_append(r,9u,"Cr:");right(r,20u,g->credits);publish(2u,r);
    label(3u,profit?" GOODS   PRICE P/L/u":selling?" GOODS   PRICE OWNED":" GOODS   PRICE STOCK");
    label(16u,profit?"SEL:Dump Hold:Prices":selling?"SEL:Dump Hold:Profit":"L/R Tabs SEL:Sell");
}
void st_draw_market_profit(const STGame *g,uint8_t selected,uint8_t resident) ST_GAME_BANKED {
    uint8_t i;
    terminal_header(g,1u,1u,resident);
    for(i=0u;i<ST_GOODS;i++)paint_good(g,i);
    st_draw_goods_icons(4u,resident);
    paint_name(selected,1u);
    detail(g,selected);
}
void st_move_market_profit(const STGame *g,uint8_t old,uint8_t selected) ST_GAME_BANKED {
    if(old==selected)return;
    paint_name(old,0u);paint_name(selected,1u);detail(g,selected);
}

#ifdef ST_MARKET_TERMINAL_PREVIEW
static void market_right5(uint8_t *out,uint16_t value){
    static const uint16_t places[]={10000u,1000u,100u,10u,1u};
    uint8_t i,started=0u;
    for(i=0u;i<5u;i++){
        uint16_t place=places[i];uint8_t digit=0u;
        while(value>=place){value-=place;++digit;}
        if(digit || started || i==4u){out[i]=(uint8_t)('0'-' '+digit);started=1u;}
        else out[i]=0u;
    }
}
/* Ordinary Buy/Sell candidate. Stock is the exact uint16 value, not K
 * notation. The six-cell final field reserves col 14 for an explicit
 * local-event marker and still fits five digits. Batch the map/attribute
 * rectangles, then use the same icon/selection/detail path as profit. */
static void normal_detail(const STGame *g,uint8_t good,uint8_t selling){
    uint8_t r[20]={0},n,status=st_trade_screen_status(g,good,selling);
    uint8_t event=st_trade_local_event(g,good,selling);
    uint16_t owned=g->cargo[good],quote=selling?g->sell_price[good]:st_game_port_buy_price(g,good);
    uint32_t interest=0u;
    if(selling && owned){
        uint32_t paid=g->cost_basis[good]/owned;
        n=st_text_append(r,0u,paid*owned!=g->cost_basis[good]?"Paid~:":"Paid: ");
        st_text_u32(r,n,paid);
        st_text_append(r,12u,"Held:");right(r,20u,owned);
    }else{
        n=st_text_append(r,0u,"Held: ");st_text_u16(r,n,owned);
        st_text_append(r,11u,"Max:");right(r,20u,status==ST_MARKET_READY?st_trade_screen_max_quantity(g,good,selling):0u);
    }
    publish(14u,r);
    if(status!=ST_MARKET_READY){
        label(15u,status_text[status]);detail_role(7u);
    }else if(selling && (uint32_t)owned*quote>ST_MAX_CREDITS-g->credits){
        label(15u,"Credit cap applies");detail_role(7u);
    }else if(event){
        label(15u,events[event]);detail_role(7u);
    }else if(g->debt>ST_BANK_MAX_DEBT_FOR_TRAVEL){
        label(15u,"Warp debt blocked");detail_role(7u);
    }else{
        uint32_t services=terminal_services(g);
        if(g->debt){interest=g->debt/10u;if(!interest)interest=1u;}
        if(interest)number(15u,"Base warp:",services+interest,0u);
        else if(services)number(15u,"Crew/cover:",services,0u);
        else if(selling){
            STMarketMargin m=st_market_margin(owned,quote,g->cost_basis[good]);
            number(15u,m.sign<0?"Loss:":"Gain:",m.total,m.sign<0?7u:m.sign>0?1u:0u);
        }else number(15u,"Free bays:",st_game_cargo_bays(g)-st_game_hold(g),0u);
    }
    VBK_REG=VBK_TILES;
    terminal_action(status==ST_MARKET_READY?(selling?ST_CTL_SELL:ST_CTL_BUY):ST_CTL_NONE);
}
void st_draw_market_terminal(const STGame *g,uint8_t selected,uint8_t selling,uint8_t resident) ST_GAME_BANKED {
    uint8_t packet[ST_GOODS*ST_TEXT_COLUMNS],*row,i;
#ifndef ST_ACHIEVEMENT_REVIEW
    const uint16_t *price=selling?g->sell_price:g->buy_price;
#endif
    const uint16_t *count=selling?g->cargo:g->galaxy.systems[g->current].stock;
    uint16_t events_mask=0u;
    terminal_header(g,selling,0u,resident);
    memset(packet,0,sizeof(packet));
    for(i=0u,row=packet;i<ST_GOODS;i++,row+=ST_TEXT_COLUMNS){
#ifdef ST_ACHIEVEMENT_REVIEW
        uint16_t port_price=selling?g->sell_price[i]:st_game_port_buy_price(g,i);
#endif
        if(i==selected)memcpy(row+1u,profit_selected_map[i],8u);
        else st_text_append(row,1u,name(i));
#ifdef ST_ACHIEVEMENT_REVIEW
        if(port_price)market_right5(row+9u,port_price);
#else
        if(price[i])market_right5(row+9u,price[i]);
#endif
        else st_text_append(row,11u,"---");
        if(st_trade_local_event(g,i,selling)){
            events_mask|=(uint16_t)(1u<<i);row[14u]='!'-' ';
        }
        market_right5(row+15u,count[i]);
    }
    set_bkg_tiles(0u,4u,20u,ST_GOODS,packet);
    memset(packet,0,sizeof(packet));
    for(i=0u,row=packet;i<ST_GOODS;i++,row+=ST_TEXT_COLUMNS){
        if(events_mask&(uint16_t)(1u<<i))memset(row+9u,7u,6u);
    }
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_tiles(0u,4u,20u,ST_GOODS,packet);
    VBK_REG=VBK_TILES;
    st_draw_goods_icons(4u,resident);
    normal_detail(g,selected,selling);
}
void st_move_market_terminal(const STGame *g,uint8_t old,uint8_t selected,uint8_t selling) ST_GAME_BANKED {
    if(old==selected)return;
    paint_name(old,0u);paint_name(selected,1u);normal_detail(g,selected,selling);
}
#endif
