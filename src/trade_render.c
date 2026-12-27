/* Original market pixel art and column layout for Starport Trader.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef __SDCC
#ifdef ST_TRADE_DIALOG_BANK63
#pragma bank 63 /* Same bank as quantity rendering; free bank-12 headroom. */
#else
#pragma bank 12
#endif
#endif
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "trade_render.h"
#include "trade_screen.h"
#include "ui_controls.h"
#ifdef ST_MARKET_PACKET_FAST
#include <string.h>
#include "ui_text_row.h"
#endif

#define TILE_COMMODITY 226u
#define MARKET_FIRST_ROW 4u
#define ICON_PALETTE_START 2u
#define PAPER RGB(31,29,22)
#define INK RGB(1,4,9)

/* The tile and palette-index orders follow st_goods. */
static const uint8_t commodity_tiles[ST_GOODS * 16u]={
    /* Water */
    0x10,0x10,0x30,0x18,0x10,0x38,0x1a,0x3c,0x32,0x7c,0x26,0x78,0x0c,0x30,0x18,0x00,
    /* Furs */
    0x00,0x44,0xaa,0x6c,0xba,0x7c,0x34,0x78,0x2a,0x7c,0xaa,0x6c,0x82,0x44,0x00,0x00,
    /* Food */
    0x08,0x08,0x04,0x10,0x18,0x3c,0x3a,0x7c,0x22,0x7c,0x06,0x78,0x0c,0x30,0x18,0x00,
    /* Ore */
    0x00,0x00,0x10,0x38,0x3a,0x3c,0x61,0x7e,0x43,0x7c,0x07,0x78,0x0e,0x30,0x00,0x00,
    /* Games */
    0x00,0x00,0x3c,0x7e,0xbd,0x66,0xf7,0x6e,0x81,0x7e,0x24,0x42,0x00,0x00,0x00,0x00,
    /* Blasters */
    0x00,0x00,0x1e,0x3e,0x33,0x7c,0xbd,0x7e,0x64,0x18,0x08,0x30,0x30,0x00,0x00,0x00,
    /* Medicine */
    0x00,0x3c,0x3c,0x00,0x3c,0x7e,0x3c,0x66,0x3c,0x5a,0x3c,0x66,0x02,0x7c,0x3c,0x00,
    /* Machines */
    0x00,0x00,0x00,0x36,0x3a,0x7c,0xab,0x6e,0xa9,0x6e,0x02,0x7c,0x2c,0x00,0x00,0x00,
    /* Alien Crystals */
    0x10,0x10,0x38,0x38,0x30,0x38,0x34,0x38,0x36,0x78,0xa5,0x7a,0x09,0x76,0x36,0x00,
    /* Robots */
    0x10,0x10,0x00,0x10,0x3c,0x7e,0xb9,0x7e,0xc5,0x56,0xbd,0x7e,0x3c,0x42,0x3c,0x00,
};
static const palette_color_t icon_palettes[5][4]={
    {INK,RGB(6,13,19),RGB(10,23,29),RGB(24,31,31)}, /* water / games */
    {INK,RGB(14,8,4),RGB(25,17,7),RGB(31,28,18)},   /* furs / food / ore */
    {INK,RGB(8,12,17),RGB(18,23,26),RGB(29,31,30)}, /* equipment */
    {INK,RGB(5,13,8),RGB(12,24,15),RGB(26,31,22)},  /* medicine */
    {INK,RGB(12,7,18),RGB(24,15,29),RGB(31,26,31)} /* crystals */
};
static const uint8_t palette_for_good[ST_GOODS]={2,3,3,3,2,4,5,4,6,4};
enum { ICONS_CLEAR, ICONS_MARKET, ICONS_CONFIRM };
static uint8_t icons_active,market_selected,market_action;
static uint16_t event_mask;
static const char *const event_names[8]={"","War","Plague","Drought","Boredom","Cold spell","Crop failure","Labor short"};
/* Palette 0 is the dark inventory/font; 2–6 remain exclusively commodity art.
 * Slot 1 identifies the mode and focused row; slot 7 is the live status.
 * The color-zero/three entries preserve strong console-font contrast. */
static const palette_color_t inventory_text[4]={INK,RGB(7,13,19),RGB(20,23,25),PAPER};
static const palette_color_t panel_body[4]={
    RGB(1,3,8),RGB(5,9,16),RGB(16,21,26),RGB(31,30,25)
};
static const palette_color_t panel_headers[3][4]={
    {RGB(5,11,19),RGB(11,18,25),RGB(20,26,31),RGB(31,30,25)},
    {RGB(3,13,13),RGB(10,21,19),RGB(23,28,24),RGB(31,30,25)},
    {RGB(13,7,3),RGB(22,15,5),RGB(29,24,16),RGB(31,30,25)}
};
/* Bright command banner and a separate light total card. Font
 * indices 0/3 are deliberately reversed on the light surfaces. */
static const palette_color_t panel_commands[3][4]={
    {RGB(23,31,25),RGB(19,26,22),RGB(8,14,17),RGB(1,4,9)},
    {RGB(20,29,31),RGB(16,24,26),RGB(8,14,17),RGB(1,4,9)},
    {RGB(31,26,13),RGB(26,20,10),RGB(12,8,5),RGB(1,4,9)}
};
static const palette_color_t panel_total[4]={
    RGB(31,30,25),RGB(24,25,22),RGB(12,17,19),RGB(1,4,9)
};
static const palette_color_t trade_headers[3][4]={
    {RGB(5,11,19),RGB(12,19,25),RGB(24,27,29),PAPER}, /* BUY: navy */
    {RGB(3,13,13),RGB(10,21,19),RGB(23,28,24),PAPER}, /* SELL: teal */
    {RGB(16,8,3),RGB(22,15,5),RGB(29,24,16),PAPER}   /* disposal */
};
static const palette_color_t trade_status[4][4]={
    {RGB(3,8,14),RGB(11,17,22),RGB(20,25,26),PAPER}, /* neutral action */
    {INK,RGB(6,13,9),RGB(10,24,14),RGB(17,31,21)}, /* actual profit */
    {INK,RGB(15,9,4),RGB(24,17,5),RGB(31,26,12)}, /* caution */
    {INK,RGB(16,6,8),RGB(25,12,13),RGB(31,18,19)} /* actual loss / event */
};
static void market_focus(uint8_t good,uint8_t palette){
    uint8_t row=MARKET_FIRST_ROW+good;
    /* Keep the authored icon and event-red price/marker independent of
     * selection. All other columns follow the selected row. */
    if(event_mask & (1u<<good)){
        fill_bkg_rect_attributes(2u,row,8u,1u,palette);
        fill_bkg_rect_attributes(15u,row,5u,1u,palette);
    }else{
        set_bkg_attribute_xy(0u,row,palette);
        fill_bkg_rect_attributes(2u,row,18u,1u,palette);
    }
}
static void status_palette(uint8_t status){
    set_bkg_palette(7u,1u,trade_status[status]);
}
void st_trade_dialog_accent(uint8_t tone) ST_TRADE_RENDER_BANKED {
    set_bkg_palette(0u,1u,panel_body);
    set_bkg_palette(1u,1u,panel_headers[tone]);
    fill_bkg_rect_attributes(0u,1u,20u,1u,1u);
    set_bkg_palette(5u,1u,panel_commands[tone]);
    set_bkg_palette(6u,1u,panel_total);
    fill_bkg_rect_attributes(0u,3u,20u,1u,5u);
    fill_bkg_rect_attributes(0u,10u,10u,2u,1u);
    fill_bkg_rect_attributes(10u,10u,1u,2u,2u);
    fill_bkg_rect_attributes(11u,10u,9u,2u,6u);
    fill_bkg_rect_attributes(0u,17u,20u,1u,1u);
}
void st_trade_profit_accent(int8_t sign,uint8_t init) ST_TRADE_RENDER_BANKED {
    status_palette(sign>0?1u:sign<0?3u:0u);
    if(init)fill_bkg_rect_attributes(0u,13u,20u,1u,7u);
}

/* GBDK's initialized console font maps ASCII 32..127 to tiles 0..95.
 * Format the whole row before touching VRAM: no repeated printf/putchar
 * calls or software decimal division for the market columns. */
static void decimal_tiles(uint8_t *ones,uint16_t value){
    /* The packet is already blank. Skip leading zeroes and give SDCC
     * constant subtractions and offsets for the remaining digits. */
    uint8_t started=0u,digit;
#define PLACE(power,offset) do { \
        if(value>=power || started){ \
            digit='0'-' '; \
            while(value>=power){value-=power;++digit;} \
            ones[-offset]=digit; \
            started=1u; \
        } \
    } while(0)
    PLACE(10000u,4);
    PLACE(1000u,3);
    PLACE(100u,2);
    PLACE(10u,1);
#undef PLACE
    *ones=(uint8_t)('0'-' '+value);
}
/* Columns 10..19 are the only per-good text that changes on a tab. */
static void market_columns(uint8_t *field,uint16_t price,uint16_t count){
    if(price)decimal_tiles(field+4u,price);
    else field[3]=field[4]='-'-' ';
    if(count>=10000u){
        decimal_tiles(field+8u,(uint16_t)(count/1000u));
        field[9]='K'-' ';
    }else decimal_tiles(field+9u,count);
}

void st_trade_render_clear(void) ST_TRADE_RENDER_BANKED {
    if(icons_active==ICONS_MARKET){
        fill_bkg_rect_attributes(1u,MARKET_FIRST_ROW,1u,ST_GOODS,0u);
        market_focus(market_selected,0u);
        if(event_mask){
            fill_bkg_rect_attributes(0u,MARKET_FIRST_ROW,1u,ST_GOODS,0u);
            fill_bkg_rect_attributes(10u,MARKET_FIRST_ROW,5u,ST_GOODS,0u);
        }
        event_mask=0u;
        fill_bkg_rect_attributes(0u,0u,20u,1u,0u);
        fill_bkg_rect_attributes(0u,2u,20u,2u,0u);
        fill_bkg_rect_attributes(0u,14u,20u,1u,0u);
        fill_bkg_rect_attributes(0u,16u,20u,1u,0u);
    }else if(icons_active==ICONS_CONFIRM){
        set_bkg_attribute_xy(19u,5u,0u);
        fill_bkg_rect_attributes(0u,3u,20u,1u,0u);
        fill_bkg_rect_attributes(0u,10u,20u,2u,0u);
        fill_bkg_rect_attributes(0u,13u,20u,1u,0u);
        fill_bkg_rect_attributes(0u,17u,20u,1u,0u);
    }
    icons_active=ICONS_CLEAR;
}

/* Full render and arrow-only render always use the same footer policy. */
static void market_footer(const STGame *g,uint8_t selected,uint8_t selling){
    static const char *const labels[]={
        "","No local quote","None aboard","Out of stock",
        "Repay debt first","Cargo hold full","Cargo bays reserved","Not enough credits"
    };
    uint8_t status=st_trade_screen_status(g,selected,selling);
    uint8_t action=(uint8_t)(status==ST_MARKET_READY);
#ifdef ST_MARKET_PACKET_FAST
    uint8_t row[ST_TEXT_COLUMNS]={0},n;
    if(event_mask & (1u<<selected)){
        uint8_t event=g->galaxy.systems[g->current].market.status;
        n=st_text_append(row,0u,selected==ST_GOOD_CRYSTALS?"Crystals":st_goods[selected].name);
        n=st_text_append(row,n,"!");
        st_text_append(row,n,event_names[event]);
    }else st_text_append(row,0u,st_goods[selected].name);
    set_bkg_tiles(0u,14u,ST_TEXT_COLUMNS,1u,row);
    memset(row,0,sizeof(row));
#ifdef ST_ACHIEVEMENT_REVIEW
    if(selling && status==ST_MARKET_READY)st_text_append(row,0u,"START: Sell all");
    else
#endif
    st_text_append(row,0u,labels[status]);
    set_bkg_tiles(0u,16u,ST_TEXT_COLUMNS,1u,row);
#else
    fill_bkg_rect(0,14,20,1,0u);
    gotoxy(0,14);
    if(event_mask & (1u<<selected)){
        uint8_t event=g->galaxy.systems[g->current].market.status;
        printf("%s!%s",selected==ST_GOOD_CRYSTALS?"Crystals":st_goods[selected].name,event_names[event]);
    }else printf("%s",st_goods[selected].name);
    fill_bkg_rect(0,16,20,1,0u);
    gotoxy(0,16);printf("%s",labels[status]);
#endif
    /* On a disrupted market, palette 7 remains the event red. A normal
     * available action is neutral; refusal still carries explicit text. */
    if(event_mask)fill_bkg_rect_attributes(0u,16u,20u,1u,status==ST_MARKET_READY?0u:7u);
    else status_palette(status==ST_MARKET_READY?0u:
        status==ST_MARKET_DEBT || status==ST_MARKET_NO_FUNDS?3u:2u);
#ifdef ST_ACHIEVEMENT_REVIEW
    if(status==ST_MARKET_DEBT)action=ST_CTL_BANK;
    if(status==ST_MARKET_FULL && st_game_hold(g))action=ST_CTL_SELL;
    if(market_action!=action && (action>1u || (market_action!=255u && market_action>1u))){
        st_ui_action_footer(action==1u?ST_CTL_QUANTITY:action,ST_CTL_BACK,0x80u);
        market_action=action;
    }
#endif
    if(market_action!=action){
        if(market_action==255u)st_ui_action_footer(action?ST_CTL_QUANTITY:ST_CTL_NONE,ST_CTL_BACK,0x80u);
        else{
            static const uint8_t quantity[10]={ST_CTL_A_TILE,0u,
                'Q'-' ','u'-' ','a'-' ','n'-' ','t'-' ','i'-' ','t'-' ','y'-' '};
            uint8_t row[10],i;
            for(i=0u;i<10u;i++)row[i]=action?quantity[i]:0u;
            /* Same-page updates retain both cap patterns and Back.
             * Only the ten-cell A span changes with availability. */
            set_bkg_tiles(0u,17u,10u,1u,row);
        }
        market_action=action;
    }
}
#ifdef ST_MARKET_PACKET_FAST
static void market_heading(uint8_t *packet,uint8_t selling,uint32_t credits){
    uint8_t pos=st_text_append(packet,0u,selling?"SELL  Cr:":"BUY  Cr:");
    st_text_u32(packet,pos,credits);
    st_text_append(packet+ST_TEXT_COLUMNS,2u,"GOODS");
    st_text_append(packet+ST_TEXT_COLUMNS,9u,"PRICE");
    st_text_append(packet+ST_TEXT_COLUMNS,15u,selling?"OWNED":"STOCK");
}
static void market_hint(uint8_t selling){
    uint8_t row[ST_TEXT_COLUMNS]={0};
    st_text_append(row,0u,selling?"SEL:Dump Hold:Profit":ST_MARKET_BUY_HINT);
    set_bkg_tiles(0u,15u,ST_TEXT_COLUMNS,1u,row);
}
#endif
#ifdef ST_MARKET_TAB_UPDATE
static void update_tab(const STGame *g,uint8_t selected,uint8_t selling,
                       const uint16_t *prices,const uint16_t *counts,uint8_t *packet){
    uint16_t previous=event_mask,bit=1u;
#ifdef ST_ACHIEVEMENT_REVIEW
    (void)prices;
#endif
    uint8_t i,*field=packet+2u*ST_TEXT_COLUMNS;
    memset(packet,0,2u*ST_TEXT_COLUMNS+10u*ST_GOODS);
    market_heading(packet,selling,g->credits);
    event_mask=0u;
    for(i=0u;i<ST_GOODS;++i,field+=10u,bit<<=1u){
#ifdef ST_ACHIEVEMENT_REVIEW
        market_columns(field,selling?g->sell_price[i]:st_game_port_buy_price(g,i),*counts++);
#else
        market_columns(field,*prices++,*counts++);
#endif
        if(st_trade_local_event(g,i,selling))event_mask|=bit;
        /* A missing quote can hide an event on just one side. Restore
         * the focused color as well as the marker when that happens. */
        if((previous^event_mask)&bit){
            uint8_t row=MARKET_FIRST_ROW+i;
            uint8_t color=(event_mask&bit)?7u:(i==selected);
            if(i!=selected)set_bkg_tile_xy(0u,row,color?'!'-' ':0u);
            set_bkg_attribute_xy(0u,row,color);
            fill_bkg_rect_attributes(10u,row,5u,1u,color);
        }
    }
    set_bkg_tiles(0u,2u,ST_TEXT_COLUMNS,2u,packet);
    set_bkg_tiles(10u,MARKET_FIRST_ROW,10u,ST_GOODS,packet+2u*ST_TEXT_COLUMNS);
    set_bkg_palette(1u,1u,trade_headers[selling]);
    if(event_mask)status_palette(3u);
    else if(previous)fill_bkg_rect_attributes(0u,16u,ST_TEXT_COLUMNS,1u,7u);
    market_hint(selling);
    market_footer(g,selected,selling);
}
#endif
void st_draw_market_prices(const STGame *g,uint8_t selected,uint8_t selling) ST_TRADE_RENDER_BANKED {
    const uint16_t *prices=selling ? g->sell_price : g->buy_price;
    const uint16_t *counts=selling ? g->cargo : g->galaxy.systems[g->current].stock;
    uint8_t i;
#ifdef ST_MARKET_PACKET_FAST
    /* One reusable 240-byte stack packet: credit/header and ten goods
     * rows (2..13), then the ten rows of attributes in the same buffer.
     * Preserve row 1's system name and never touch offscreen cells. */
    uint8_t packet[(ST_GOODS+2u)*ST_TEXT_COLUMNS],*row_tiles=packet;
    uint8_t pos;
#ifdef ST_MARKET_TAB_UPDATE
    /* Every full page draw calls st_trade_render_clear first. Only a
     * direct tab key can arrive with the price screen still intact. */
    if(icons_active==ICONS_MARKET){
        update_tab(g,selected,selling,prices,counts,packet);
        return;
    }
#endif
#endif
    event_mask=0u;
    market_action=255u;
    set_bkg_palette(0u,1u,inventory_text);
#ifdef ST_MARKET_PACKET_FAST
    memset(packet,0,sizeof(packet));
    pos=st_text_u16(packet,st_text_append(packet,0u,"MARKET  HOLD "),st_game_hold(g));
    pos=st_text_append(packet,pos,"/");
    st_text_u16(packet,pos,st_game_cargo_bays(g));
    set_bkg_tiles(0u,0u,ST_TEXT_COLUMNS,1u,packet);
    memset(packet,0,ST_TEXT_COLUMNS);
    market_heading(packet,selling,g->credits);
    row_tiles=packet+2u*ST_TEXT_COLUMNS;
#else
    fill_bkg_rect(0u,0u,20u,1u,0u);
    gotoxy(0,0);printf("MARKET  HOLD %u/%u",(unsigned)st_game_hold(g),(unsigned)st_game_cargo_bays(g));
    gotoxy(2,3);printf("GOODS");
    gotoxy(9,3);printf("PRICE");
    gotoxy(15,3);printf("%s",selling ? "OWNED" : "STOCK");
#endif
    set_bkg_data(TILE_COMMODITY,ST_GOODS,commodity_tiles);
    set_bkg_palette(ICON_PALETTE_START,5u,icon_palettes[0]);
    for(i=0;i<ST_GOODS;i++){
        const char *name=i==ST_GOOD_CRYSTALS ? "Crystals" : st_goods[i].name;
#ifdef ST_MARKET_PACKET_FAST
        uint8_t *tiles=row_tiles,j=2u;
#else
        uint8_t row=(uint8_t)(MARKET_FIRST_ROW+i);
        uint8_t tiles[20]={0},j=2u;
#endif
#ifdef ST_ACHIEVEMENT_REVIEW
        uint16_t port_price=selling?g->sell_price[i]:st_game_port_buy_price(g,i);
#endif
        uint8_t event=st_trade_local_event(g,i,selling);
        if(event)event_mask|=(uint16_t)(1u<<i);
        tiles[0]=i==selected ? '>'-' ' : event?'!'-' ':0u;
        tiles[1]=(uint8_t)(TILE_COMMODITY+i);
        while(*name && j<10u)tiles[j++]=(uint8_t)(*name++-' ');
#ifdef ST_ACHIEVEMENT_REVIEW
        market_columns(tiles+10u,port_price,counts[i]);
#else
        market_columns(tiles+10u,prices[i],counts[i]);
#endif
#ifdef ST_MARKET_PACKET_FAST
        row_tiles+=ST_TEXT_COLUMNS;
#else
        set_bkg_tiles(0,row,20u,1u,tiles);
        set_bkg_attribute_xy(1,row,palette_for_good[i]);
        if(event){
            set_bkg_attribute_xy(0u,row,7u);
            fill_bkg_rect_attributes(10u,row,5u,1u,7u);
        }
#endif
    }
#ifdef ST_MARKET_PACKET_FAST
    set_bkg_tiles(0u,2u,ST_TEXT_COLUMNS,ST_GOODS+2u,packet);
#ifdef ST_MARKET_TAB_UPDATE
    /* Encode the final color ownership directly instead of painting
     * icon/event/selection spans in separate VRAM operations. */
    row_tiles=packet;
    for(i=0u;i<ST_GOODS;i++,row_tiles+=ST_TEXT_COLUMNS){
        memset(row_tiles,i==selected?1u:0u,ST_TEXT_COLUMNS);
        row_tiles[1]=palette_for_good[i];
        if(event_mask&(1u<<i)){
            row_tiles[0]=7u;
            memset(row_tiles+10u,7u,5u);
        }
    }
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_tiles(0u,MARKET_FIRST_ROW,ST_TEXT_COLUMNS,ST_GOODS,packet);
    VBK_REG=VBK_TILES;
#else
    /* The full-erase path already has a neutral attribute plane. Publish
     * the icon column in one pass and color only the exceptional spans. */
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_tiles(1u,MARKET_FIRST_ROW,1u,ST_GOODS,palette_for_good);
    VBK_REG=VBK_TILES;
    if(event_mask){
        uint16_t bits=event_mask;
        for(i=MARKET_FIRST_ROW;bits;++i,bits>>=1u){
            if(bits&1u){
                set_bkg_attribute_xy(0u,i,7u);
                fill_bkg_rect_attributes(10u,i,5u,1u,7u);
            }
        }
    }
#endif
#endif
    icons_active=ICONS_MARKET;
    market_selected=selected;
    set_bkg_palette(1u,1u,trade_headers[selling?1u:0u]);
    fill_bkg_rect_attributes(0u,0u,20u,1u,1u);
    fill_bkg_rect_attributes(0u,2u,20u,2u,1u);
    fill_bkg_rect_attributes(0u,14u,20u,1u,1u);
#ifndef ST_MARKET_TAB_UPDATE
    market_focus(selected,1u);
#endif
    if(event_mask)status_palette(3u);
    fill_bkg_rect_attributes(0u,16u,20u,1u,7u);
    market_footer(g,selected,selling);
#ifdef ST_MARKET_PACKET_FAST
    market_hint(selling);
#endif
}

/* Arrow-only input does not change quotes, stock, art or the market tab.
 * Keep all existing tiles and attributes; update just the cursor and footer.
 */
void st_move_market_cursor(const STGame *g,uint8_t previous,uint8_t selected,uint8_t selling) ST_TRADE_RENDER_BANKED {
    if(previous==selected)return;
    gotoxy(0,MARKET_FIRST_ROW+previous);putchar(event_mask&(1u<<previous)?'!':' ');
    gotoxy(0,MARKET_FIRST_ROW+selected);putchar('>');
    market_focus(previous,0u);
    market_focus(selected,1u);
    market_selected=selected;
    market_footer(g,selected,selling);
}
void st_draw_trade_icon(uint8_t commodity) ST_TRADE_RENDER_BANKED {
    uint8_t palette=palette_for_good[commodity];
    set_bkg_data(TILE_COMMODITY,1u,commodity_tiles+commodity*16u);
    set_bkg_palette(palette,1u,icon_palettes[palette-ICON_PALETTE_START]);
    set_bkg_tile_xy(19,5,TILE_COMMODITY);
    set_bkg_attribute_xy(19,5,palette);
    icons_active=ICONS_CONFIRM;
}

/* The market starts on row 4, destination estimates on row 5.
 * Both callers own palette slots 2..6 and claim attribute cleanup. */
void st_draw_goods_icons(uint8_t row,uint8_t resident) ST_TRADE_RENDER_BANKED {
    uint8_t i,tiles[ST_GOODS];
    VBK_REG=VBK_TILES;
    if(!resident)set_bkg_data(TILE_COMMODITY,ST_GOODS,commodity_tiles);
    set_bkg_palette(ICON_PALETTE_START,5u,icon_palettes[0]);
    for(i=0u;i<ST_GOODS;i++)tiles[i]=TILE_COMMODITY+i;
    set_bkg_tiles(0u,row,1u,ST_GOODS,tiles);
    VBK_REG=VBK_ATTRIBUTES;
    set_bkg_tiles(0u,row,1u,ST_GOODS,palette_for_good);
    VBK_REG=VBK_TILES;
}

#ifdef ST_ACHIEVEMENT_REVIEW
/* Show only goods actually aboard on the Sell All receipt. Reserve slots 5 and 6
 * for cool and warm cargo so the text keeps its gain/loss colors. */
void st_draw_ledger_icons(const uint8_t *ids,uint8_t count) ST_TRADE_RENDER_BANKED {
    uint8_t i;
    VBK_REG=VBK_TILES;
    set_bkg_data(TILE_COMMODITY,ST_GOODS,commodity_tiles);
    set_bkg_palette(5u,2u,icon_palettes[0]);
    for(i=0u;i<count;i++){
        set_bkg_tile_xy(0u,5u+i,TILE_COMMODITY+ids[i]);
        set_bkg_attribute_xy(0u,5u+i,palette_for_good[ids[i]]==3u?6u:5u);
    }
}
#endif
