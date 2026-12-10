/* Banked shared market/orbit quantity dialog. GPL-2.0-or-later. */
#ifdef __SDCC
#ifdef ST_TRADE_DIALOG_BANK63
#pragma bank 63 /* 64+ bank builds: keep room for gameplay A/B references. */
#else
#pragma bank 14
#endif
#endif
#include <gb/gb.h>
#include <gbdk/console.h>
#include "ui_colors.h"
#include <stdio.h>
#include "trade_dialog_ui.h"
#include "trade_render.h"
#include "trade_screen.h"
#ifndef ST_TRADE_TEXT_REFERENCE
#include <string.h>
#include "ui_text_row.h"
static void trade_number_row(uint8_t y,const char *label,uint16_t value){
    uint8_t row[ST_TEXT_COLUMNS]={0};
    st_text_u16(row,st_text_append(row,0u,label),value);
    set_bkg_tiles(0u,y,ST_TEXT_COLUMNS,1u,row);
}
#else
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
#endif

/* Quantity-only redraw preserves the static icon and other fields. */
void st_draw_trade_values(const STGame *g,uint8_t selected,uint8_t selling,uint8_t quantity,uint8_t limit,uint8_t clear,uint16_t price) ST_GAME_BANKED {
    uint32_t basis,proceeds,total=(uint32_t)quantity*price;
#ifdef ST_TRADE_TEXT_REFERENCE
    if(clear)fill_bkg_rect(0,10,20,selling?4u:2u,0u);
    gotoxy(0,10);printf("Quantity: %u / %u",(unsigned)quantity,(unsigned)limit);
    gotoxy(0,11);printf("Total: ");print_credits(total);
    if(selling){
        st_trade_sale_preview(g,selected,quantity,price,&basis,&proceeds);
        gotoxy(0,12);printf("Basis: ");print_credits(basis);
        gotoxy(0,13);
        printf("%s",proceeds>=basis?"Profit: ":"Loss: ");
        print_credits(proceeds>=basis?proceeds-basis:basis-proceeds);
        if(proceeds!=total)printf("*");
        st_trade_profit_accent(proceeds>basis?1:proceeds<basis?-1:0,(uint8_t)!clear);
    }
#else
    /* Compose 2/4 complete rows, then publish one rectangular transfer.
     * Padding erases stale digits on decreasing quantities; do not touch
     * the static icon, labels, or attributes on partial updates. */
    uint8_t tiles[4u*ST_TEXT_COLUMNS],pos;
    memset(tiles,0,selling?sizeof(tiles):2u*ST_TEXT_COLUMNS);
    pos=st_text_append(tiles,0u,"Quantity: ");
    pos=st_text_u16(tiles,pos,quantity);
    pos=st_text_append(tiles,pos," / ");
    st_text_u16(tiles,pos,limit);
    st_text_u32(tiles+ST_TEXT_COLUMNS,st_text_append(tiles+ST_TEXT_COLUMNS,0u,"Total: "),total);
    if(selling){
        uint8_t *row=tiles+2u*ST_TEXT_COLUMNS;
        st_trade_sale_preview(g,selected,quantity,price,&basis,&proceeds);
        st_text_u32(row,st_text_append(row,0u,"Basis: "),basis);
        row+=ST_TEXT_COLUMNS;
        pos=st_text_append(row,0u,proceeds>=basis?"Profit: ":"Loss: ");
        pos=st_text_u32(row,pos,proceeds>=basis?proceeds-basis:basis-proceeds);
        if(proceeds!=total)st_text_append(row,pos,"*");
    }
    set_bkg_tiles(0u,10u,ST_TEXT_COLUMNS,selling?4u:2u,tiles);
    if(selling)st_trade_profit_accent(proceeds>basis?1:proceeds<basis?-1:0,(uint8_t)!clear);
#endif
}
void st_draw_trade_dialog(const STGame *g,uint8_t selected,uint8_t dumping,uint8_t tab_sell,uint8_t quantity,uint8_t maxq,uint16_t price) ST_GAME_BANKED {
        gotoxy(0,3);printf("%s: %s",dumping==1u?"Dump":dumping==2u?"Jettison":dumping==3u?"Take":dumping==4u?"Buy":dumping==5u?"Sell":tab_sell?"Sell":"Buy",dumping==2u && selected==ST_GOOD_CRYSTALS?"Crystals":st_goods[selected].name);
        /* Legal local sale does not make controlled cargo safe in a patrol.
         * State the existing rule before acquisition, never suggest a route. */
        if((selected==ST_GOOD_BLASTERS || selected==ST_GOOD_CRYSTALS) &&
           ((!dumping && !tab_sell) || dumping==3u || dumping==4u)){
            gotoxy(0,4);printf("Patrol seizure risk");
        }
#ifdef ST_TRADE_TEXT_REFERENCE
        gotoxy(0,5);printf("Price: %u",(unsigned)price);
#else
        trade_number_row(5u,"Price: ",price);
#endif
        st_draw_trade_icon(selected);
        st_trade_dialog_accent(dumping==1u || dumping==2u || dumping==3u?ST_TRADE_TONE_CAUTION:
            dumping==5u || (!dumping && tab_sell)?ST_TRADE_TONE_SELL:ST_TRADE_TONE_BUY);
#ifdef ST_TRADE_TEXT_REFERENCE
        gotoxy(0,6);printf("Owned: %u",(unsigned)g->cargo[selected]);
        gotoxy(0,7);
        if(dumping==2u)printf("Risk: police record");
        else if(dumping==5u || (!dumping && tab_sell))printf("Can sell: %u",(unsigned)maxq);
        else if(dumping==1u)printf("Can dump: %u",(unsigned)maxq);
        else printf("Available: %u",(unsigned)(dumping==3u || dumping==4u?g->encounter.session.opponent.cargo[selected]:g->galaxy.systems[g->current].stock[selected]));
        {
            uint16_t used=st_game_hold(g),bays=st_game_cargo_bays(g);
            gotoxy(0,8);printf("Free bays: %u",(unsigned)(used>=bays?0u:bays-used));
        }
        if(!dumping && !tab_sell && g->leave_empty){gotoxy(0,9);printf("Leave empty: %u",(unsigned)g->leave_empty);}
#else
        trade_number_row(6u,"Owned: ",g->cargo[selected]);
        if(dumping==2u){gotoxy(0,7);printf("Risk: police record");}
        else if(dumping==5u || (!dumping && tab_sell))trade_number_row(7u,"Can sell: ",maxq);
        else if(dumping==1u)trade_number_row(7u,"Can dump: ",maxq);
        else trade_number_row(7u,"Available: ",dumping==3u || dumping==4u?g->encounter.session.opponent.cargo[selected]:g->galaxy.systems[g->current].stock[selected]);
        {
            uint16_t used=st_game_hold(g),bays=st_game_cargo_bays(g);
            trade_number_row(8u,"Free bays: ",used>=bays?0u:bays-used);
        }
        if(!dumping && !tab_sell && g->leave_empty)trade_number_row(9u,"Leave empty: ",g->leave_empty);
#endif
        else if((dumping==5u || (!dumping && tab_sell)) && (uint32_t)maxq*price>ST_MAX_CREDITS-g->credits){
            gotoxy(0,9);printf("* Credit cap applies");
        }
        st_draw_trade_values(g,selected,(uint8_t)(dumping==5u || (!dumping && tab_sell)),quantity,maxq,0u,price);
        gotoxy(0,14);printf("Up/Dn: +/-1");
        gotoxy(0,15);printf("Left/Right: +/-5");
        gotoxy(0,16);printf("SEL: Max / 1");
        st_ui_footer_text("A: OK      B: Cancel");
}
