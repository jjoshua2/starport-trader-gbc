/* Original market pixel art and column layout for Starport Trader.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef __SDCC
#pragma bank 12
#endif
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include "trade_render.h"
#include "trade_screen.h"

#define TILE_COMMODITY 226u
#define MARKET_FIRST_ROW 4u
#define ICON_PALETTE_START 2u
#define PAPER RGB(31,30,25)

/* The tile and palette-index orders follow st_goods. */
static const uint8_t commodity_tiles[ST_GOODS * 16u]={
    /* Water */
    0x00,0x00,0x10,0x10,0x28,0x38,0x28,0x38,0x5c,0x64,0x7c,0x44,0x38,0x38,0x00,0x00,
    /* Furs */
    0x00,0x00,0x36,0x36,0x4a,0x7e,0x66,0x5a,0x76,0x4a,0x5f,0x63,0x3e,0x3e,0x00,0x00,
    /* Food */
    0x08,0x08,0x10,0x10,0x28,0x28,0x54,0x7c,0x54,0x6c,0x7e,0x46,0x38,0x38,0x00,0x00,
    /* Ore */
    0x00,0x00,0x18,0x18,0x24,0x3c,0x4e,0x76,0x5d,0x6f,0x6e,0x70,0x3e,0x3e,0x00,0x00,
    /* Games */
    0x00,0x00,0x3c,0x3c,0x42,0x7e,0x5e,0x72,0x7e,0x76,0x6e,0x66,0x00,0x00,0x00,0x00,
    /* Blasters */
    0x00,0x00,0x1c,0x14,0x62,0x7e,0x43,0x7f,0x7c,0x78,0x30,0x30,0x30,0x30,0x00,0x00,
    /* Medicine */
    0x00,0x00,0x3e,0x3e,0x7e,0x42,0x7e,0x52,0x7e,0x7a,0x7e,0x52,0x7e,0x7e,0x00,0x00,
    /* Machines */
    0x00,0x00,0x34,0x34,0x4c,0x7c,0x4e,0x66,0x64,0x6c,0x64,0x7c,0x38,0x38,0x00,0x00,
    /* Alien Crystals */
    0x08,0x08,0x14,0x1c,0x14,0x1c,0x56,0x5a,0xbe,0xf2,0xbc,0xd4,0x78,0x78,0x00,0x00,
    /* Robots */
    0x10,0x10,0x00,0x10,0x7c,0x7c,0xaa,0xfe,0x82,0xfe,0xba,0xfe,0x7c,0x7c,0x00,0x00,
};
static const palette_color_t icon_palettes[5][4]={
    {PAPER,RGB(15,26,29),RGB(5,17,24),RGB(1,6,12)},    /* Water and games */
    {PAPER,RGB(30,23,12),RGB(20,13,8),RGB(9,5,3)},     /* Furs, food and ore */
    {PAPER,RGB(22,24,25),RGB(10,16,18),RGB(3,8,11)},   /* Blasters, machines and robots */
    {PAPER,RGB(17,26,17),RGB(5,19,11),RGB(2,7,5)},     /* Medicine */
    {PAPER,RGB(25,19,29),RGB(16,10,23),RGB(7,3,12)}    /* Crystals */
};
static const uint8_t palette_for_good[ST_GOODS]={2,3,3,3,2,4,5,4,6,4};
enum { ICONS_CLEAR, ICONS_MARKET, ICONS_CONFIRM };
static uint8_t icons_active,market_selected;
static uint16_t event_mask;
static const char *const event_names[8]={"","War","Plague","Drought","Boredom","Cold spell","Crop failure","Labor short"};
/* Palette 0 is the paper/font; 2–6 remain exclusively commodity art.
 * Slot 1 identifies the mode and focused name; slot 7 is the live status.
 * The color-zero/three entries preserve strong console-font contrast. */
static const palette_color_t trade_headers[3][4]={
    {RGB(3,9,17),RGB(10,17,24),RGB(23,27,29),PAPER}, /* BUY: navy */
    {RGB(2,12,11),RGB(9,21,18),RGB(23,28,24),PAPER}, /* SELL: teal */
    {RGB(16,8,3),RGB(22,15,5),RGB(29,24,16),PAPER}   /* disposal */
};
static const palette_color_t trade_status[4][4]={
    {PAPER,RGB(23,25,26),RGB(9,14,21),RGB(3,6,13)}, /* neutral */
    {PAPER,RGB(19,25,19),RGB(5,15,9),RGB(1,9,4)},   /* ready/profit */
    {PAPER,RGB(29,23,13),RGB(18,10,2),RGB(12,5,0)},  /* caution */
    {PAPER,RGB(29,20,18),RGB(20,7,8),RGB(14,2,3)}    /* loss/blocked */
};
static void market_focus(uint8_t good,uint8_t palette){
    /* Do not tint the adjacent commodity tile (column 1). */
    fill_bkg_rect_attributes(2u,MARKET_FIRST_ROW+good,8u,1u,palette);
}
static void status_palette(uint8_t status){
    set_bkg_palette(7u,1u,trade_status[status]);
}
void st_trade_dialog_accent(uint8_t tone) ST_TRADE_RENDER_BANKED {
    set_bkg_palette(1u,1u,trade_headers[tone]);
    fill_bkg_rect_attributes(0u,3u,20u,1u,1u);
}
void st_trade_profit_accent(int8_t sign,uint8_t init) ST_TRADE_RENDER_BANKED {
    status_palette(sign>0?1u:sign<0?3u:0u);
    if(init)fill_bkg_rect_attributes(0u,13u,20u,1u,7u);
}

/* GBDK's initialized console font maps ASCII 32..127 to tiles 0..95.
 * Format the whole row before touching VRAM: no repeated printf/putchar
 * calls or software decimal division for the market columns. */
static const uint16_t powers10[5]={1u,10u,100u,1000u,10000u};
static void decimal_tiles(uint8_t *field,uint16_t value,uint8_t width){
    uint8_t started=0u;
    while(width){
        uint16_t place=powers10[--width];
        uint8_t digit=0u;
        while(value>=place){value-=place;++digit;}
        if(digit || started || !width){
            *field++=(uint8_t)('0'-' '+digit);
            started=1u;
        }else *field++=0u;
    }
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
        fill_bkg_rect_attributes(0u,2u,20u,1u,0u);
        fill_bkg_rect_attributes(0u,16u,20u,1u,0u);
    }else if(icons_active==ICONS_CONFIRM){
        set_bkg_attribute_xy(19u,5u,0u);
        fill_bkg_rect_attributes(0u,3u,20u,1u,0u);
        fill_bkg_rect_attributes(0u,13u,20u,1u,0u);
    }
    icons_active=ICONS_CLEAR;
}

/* Full render and arrow-only render always use the same footer policy. */
static void market_footer(const STGame *g,uint8_t selected,uint8_t selling){
    static const char *const labels[]={
        "A: Quantity","No local quote","None aboard","Out of stock",
        "Repay debt first","Cargo hold full","Cargo bays reserved","Not enough credits"
    };
    uint8_t status=st_trade_screen_status(g,selected,selling);
    fill_bkg_rect(0,14,20,1,0u);
    gotoxy(0,14);
    if(event_mask & (1u<<selected)){
        uint8_t event=g->galaxy.systems[g->current].market.status;
        printf("%s!%s",selected==ST_GOOD_CRYSTALS?"Crystals":st_goods[selected].name,event_names[event]);
    }else printf("%s",st_goods[selected].name);
    fill_bkg_rect(0,16,20,1,0u);
    gotoxy(0,16);printf("%s",labels[status]);
    /* On a disrupted market, palette 7 remains the event red. A normal
     * available action is neutral; refusal still carries explicit text. */
    if(event_mask)fill_bkg_rect_attributes(0u,16u,20u,1u,status==ST_MARKET_READY?0u:7u);
    else status_palette(status==ST_MARKET_READY?1u:
        status==ST_MARKET_DEBT || status==ST_MARKET_NO_FUNDS?3u:2u);
}
void st_draw_market_prices(const STGame *g,uint8_t selected,uint8_t selling) ST_TRADE_RENDER_BANKED {
    const uint16_t *prices=selling ? g->sell_price : g->buy_price;
    const uint16_t *counts=selling ? g->cargo : g->galaxy.systems[g->current].stock;
    uint8_t i;
    event_mask=0u;
    set_bkg_data(TILE_COMMODITY,ST_GOODS,commodity_tiles);
    set_bkg_palette(ICON_PALETTE_START,5u,icon_palettes[0]);
    gotoxy(2,3);printf("GOODS");
    gotoxy(9,3);printf("PRICE");
    gotoxy(15,3);printf("%s",selling ? "OWNED" : "STOCK");
    for(i=0;i<ST_GOODS;i++){
        uint8_t row=(uint8_t)(MARKET_FIRST_ROW+i);
        const char *name=i==ST_GOOD_CRYSTALS ? "Crystals" : st_goods[i].name;
        uint8_t tiles[20]={0},j=2u;
        uint8_t event=st_trade_local_event(g,i,selling);
        if(event)event_mask|=(uint16_t)(1u<<i);
        tiles[0]=i==selected ? '>'-' ' : event?'!'-' ':0u;
        tiles[1]=(uint8_t)(TILE_COMMODITY+i);
        while(*name && j<10u)tiles[j++]=(uint8_t)(*name++-' ');
        if(prices[i])decimal_tiles(tiles+10u,prices[i],5u);
        else tiles[13]=tiles[14]='-'-' ';
        if(counts[i]>=10000u){
            decimal_tiles(tiles+16u,(uint16_t)(counts[i]/1000u),3u);
            tiles[19]='K'-' ';
        }else decimal_tiles(tiles+16u,counts[i],4u);
        set_bkg_tiles(0,row,20u,1u,tiles);
        set_bkg_attribute_xy(1,row,palette_for_good[i]);
        if(event){
            set_bkg_attribute_xy(0u,row,7u);
            fill_bkg_rect_attributes(10u,row,5u,1u,7u);
        }
    }
    icons_active=ICONS_MARKET;
    market_selected=selected;
    set_bkg_palette(1u,1u,trade_headers[selling?1u:0u]);
    fill_bkg_rect_attributes(0u,2u,20u,1u,1u);
    market_focus(selected,1u);
    if(event_mask)status_palette(3u);
    fill_bkg_rect_attributes(0u,16u,20u,1u,7u);
    market_footer(g,selected,selling);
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
