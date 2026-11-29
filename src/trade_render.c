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
static uint8_t icons_active;

/* GBDK console printf does not implement integer field padding. */
static void print_count(uint16_t value,uint8_t width){
    char field[6];
    field[width]='\0';
    do{
        field[--width]=(char)('0'+value%10u);
        value/=10u;
    }while(value && width);
    while(width)field[--width]=' ';
    printf("%s",field);
}

void st_trade_render_clear(void) ST_TRADE_RENDER_BANKED {
    if(icons_active==ICONS_MARKET)fill_bkg_rect_attributes(1,MARKET_FIRST_ROW,1,ST_GOODS,0);
    if(icons_active==ICONS_CONFIRM)set_bkg_attribute_xy(19,5,0);
    icons_active=ICONS_CLEAR;
}

static void draw_inventory_rows(const uint16_t *counts,const uint16_t *prices,uint8_t selected){
    uint8_t i;
    set_bkg_data(TILE_COMMODITY,ST_GOODS,commodity_tiles);
    set_bkg_palette(ICON_PALETTE_START,5u,icon_palettes[0]);
    gotoxy(2,3);printf("GOODS");
    for(i=0;i<ST_GOODS;i++){
        uint8_t row=(uint8_t)(MARKET_FIRST_ROW+i);
        const char *name=prices && i==ST_GOOD_CRYSTALS ? "Crystals" : st_goods[i].name;
        gotoxy(0,row);putchar(i==selected ? '>' : ' ');
        set_bkg_tile_xy(1,row,(uint8_t)(TILE_COMMODITY+i));
        set_bkg_attribute_xy(1,row,palette_for_good[i]);
        gotoxy(2,row);printf("%s",name);
        if(prices){
            gotoxy(10,row);
            if(prices[i])print_count(prices[i],5u);
            else printf("   --");
        }
        gotoxy(16,row);
        if(counts[i]>=10000u){
            print_count((uint16_t)(counts[i]/1000u),3u);
            putchar('K');
        }else print_count(counts[i],4u);
    }
    icons_active=ICONS_MARKET;
}

void st_draw_market_prices(const STGame *g,uint8_t selected,uint8_t selling) ST_TRADE_RENDER_BANKED {
    const uint16_t *prices=selling ? g->sell_price : g->buy_price;
    const uint16_t *counts=selling ? g->cargo : g->galaxy.systems[g->current].stock;
    gotoxy(9,3);printf("PRICE");
    gotoxy(15,3);printf("%s",selling ? "OWNED" : "STOCK");
    draw_inventory_rows(counts,prices,selected);
}

void st_draw_trade_icon(uint8_t commodity) ST_TRADE_RENDER_BANKED {
    uint8_t palette=palette_for_good[commodity];
    set_bkg_data(TILE_COMMODITY,1u,commodity_tiles+commodity*16u);
    set_bkg_palette(palette,1u,icon_palettes[palette-ICON_PALETTE_START]);
    set_bkg_tile_xy(19,5,TILE_COMMODITY);
    set_bkg_attribute_xy(19,5,palette);
    icons_active=ICONS_CONFIRM;
}

void st_draw_cargo_recycle(const STGame *g,uint8_t selected,uint8_t quantity,uint8_t limit) ST_TRADE_RENDER_BANKED {
    gotoxy(0,2);printf("CARGO RECYCLE");
    if(!quantity){
        gotoxy(15,3);printf("OWNED");
        draw_inventory_rows(g->cargo,0,selected);
        gotoxy(0,15);printf("Used bays: %u/%u",(unsigned)st_game_hold(g),(unsigned)st_game_cargo_bays(g));
        if(limit){gotoxy(0,16);printf("A: QUANTITY");}
        gotoxy(0,17);printf("B: BACK");
    }else{
        gotoxy(0,4);printf("%s",st_goods[selected].name);
        st_draw_trade_icon(selected);
        gotoxy(0,7);printf("Quantity: %u / %u",(unsigned)quantity,(unsigned)limit);
        gotoxy(0,9);printf("No payment received");
        gotoxy(0,14);printf("UP/DN +/-1");
        gotoxy(0,15);printf("LEFT/RIGHT +/-5");
        gotoxy(0,17);printf("A: RECYCLE  B: BACK");
    }
}
