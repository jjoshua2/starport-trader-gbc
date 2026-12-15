/* Banked shared market/orbit quantity dialog. GPL-2.0-or-later. */
#ifdef __SDCC
#ifdef ST_TRADE_DIALOG_BANK63
#pragma bank 63 /* 64+ bank builds: keep room for gameplay A/B references. */
#else
#pragma bank 31 /* Compact build shares the renderer bank. Bank 14 is full. */
#endif
#endif
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include <string.h>
#include "trade_dialog_ui.h"
#include "trade_render.h"
#include "trade_screen.h"
#include "trade_panels.h"
#include "ui_controls.h"
#include "ui_font.h"
#include "ui_text_row.h"
#include "resource_preview.h"
#include "main_screen.h"
#include "cinematic.h"
#include "yard_preview.h"

static uint8_t extent(uint16_t value,uint16_t cap){
    if(!cap || !value)return 0u;
    if(value>=cap)return 40u;
    return (uint8_t)((uint32_t)value*40u/cap);
}

/* A pale core is kept, a taller mint band is added, amber stripes
 * leave the ship. Shape carries direction even without the pulse. */
void st_resource_track(uint8_t x,uint8_t y,uint8_t base,uint8_t palette,
    uint16_t now,uint16_t after,uint16_t cap) ST_GAME_BANKED {
    static const uint8_t masks[]={0,128,192,224,240,248,252,254,255};
    uint8_t data[80]={0},map[5],i,*t=data,kept,delta;
    uint8_t gain=after>now;
    uint8_t lo=extent(gain?now:after,cap),hi=extent(gain?after:now,cap);
    if(now!=after && lo==hi && hi<40u && cap)++hi;
    for(i=0u;i<5u;++i,t+=16){
        map[i]=base+i;
        kept=masks[lo>=8u?8u:lo];
        delta=kept^masks[hi>=8u?8u:hi];
        lo=lo>8u?lo-8u:0u;
        hi=hi>8u?hi-8u:0u;
        t[4]=t[10]=~delta;
        t[5]=t[11]=delta;
        t[6]=t[8]=kept;
        t[7]=kept|(gain?delta:delta&0x55u);
        t[9]=kept|(gain?delta:delta&0xaau);
    }
    VBK_REG=VBK_TILES;
    set_bkg_data(base,5u,data);
    set_bkg_tiles(x,y,5u,1u,map);
    fill_bkg_rect_attributes(x,y,5u,1u,palette);
    VBK_REG=VBK_TILES;
}

static void hold_preview(const STGame *g,uint8_t quantity,uint8_t selling){
    uint8_t row[20]={0},n,cap=st_game_cargo_bays(g);
    uint16_t used=st_game_hold(g);
    uint8_t out=selling || st_main_dumping==1u || st_main_dumping==2u;
    uint16_t after=out?used-quantity:used+quantity;
    n=st_text_append(row,0u,cap>=100u?"H:":"Hold ");
    n=st_text_u16(row,n,used);row[n++]='>'-' ';
    n=st_text_u16(row,n,after);row[n++]='/'-' ';
    st_text_u16(row,n,cap);
    set_bkg_tiles(0u,16u,15u,1u,row);
    st_resource_track(15u,16u,210u,0u,used,after,cap);
    st_yard_highlight(out?ST_HOLD_OUT:ST_HOLD_IN);
}


/* Every value finishes at column 19. All rows are prepared in RAM;
 * the item illustration owns columns 0..3, rows 5..8. Column 4
 * carries a thin separator. No text enters the artwork. */
static void trade_field(uint8_t *row,uint8_t x,const char *label,uint32_t value,uint8_t star){
    uint8_t digits[20],n,i,at;
    n=st_text_u32(digits,0u,value);
    st_text_append(row,x,label);
    at=(uint8_t)(20u-n-star);
    for(i=0u;i<n;++i)row[at+i]=digits[i];
    if(star)row[19u]='*'-' ';
}
static void trade_number_row(uint8_t y,const char *label,uint16_t value){
    uint8_t row[20]={0};
    trade_field(row,5u,label,value,0u);
    set_bkg_tiles(5u,y,15u,1u,row+5u);
}

/* Keep quantity and all sale calculations on the original controller
 * path, including saturated credit cap and exact cost basis. Only the
 * position of the text changes. Reference mode publishes individual
 * cells for the existing batched-text latency comparison. */
void st_draw_trade_values(const STGame *g,uint8_t selected,uint8_t selling,uint8_t quantity,uint8_t limit,uint8_t clear,uint16_t price) ST_GAME_BANKED {
    uint32_t basis=0,proceeds=0,total=(uint32_t)quantity*price;
    uint8_t tiles[4u*20u]={0},digits[20],n,i;
    n=st_text_u16(digits,0u,quantity);
    n=st_text_append(digits,n," / ");
    n=st_text_u16(digits,n,limit);
    /* Split the two dynamic rows into a 10-column quantity panel and
     * a nine-column total panel, with a single divider tile. Even
     * 255 / 255 and the maximum eight-digit gross fit without clipping. */
    st_text_append(tiles,1u,"Quantity");
    st_text_append(tiles,13u,"Total");
    tiles[10u]=ST_TRADE_PANEL_DIVIDER_TILE;
    tiles[30u]=ST_TRADE_PANEL_DIVIDER_TILE;
    {
        uint8_t at=(uint8_t)((10u-n)/2u);
        for(i=0u;i<n;++i)tiles[20u+at+i]=digits[i];
        n=st_text_u32(digits,0u,total);
        at=(uint8_t)(11u+(9u-n)/2u);
        for(i=0u;i<n;++i)tiles[20u+at+i]=digits[i];
    }
    if(selling){
        st_trade_sale_preview(g,selected,quantity,price,&basis,&proceeds);
        trade_field(tiles+40u,0u,"Basis:",basis,0u);
        trade_field(tiles+60u,0u,proceeds>=basis?"Profit:":"Loss:",
            proceeds>=basis?proceeds-basis:basis-proceeds,(uint8_t)(proceeds!=total));
    }
#ifdef ST_TRADE_TEXT_REFERENCE
    {
        uint8_t y,x;
        for(y=0u;y<(selling?4u:2u);++y)
            for(x=0u;x<20u;++x)set_bkg_tile_xy(x,10u+y,tiles[20u*y+x]);
    }
#else
    set_bkg_tiles(0u,10u,20u,selling?4u:2u,tiles);
#endif
    hold_preview(g,quantity,selling);
    if(selling)st_trade_profit_accent(proceeds>basis?1:proceeds<basis?-1:0,(uint8_t)!clear);
}

void st_draw_trade_dialog(const STGame *g,uint8_t selected,uint8_t dumping,uint8_t tab_sell,uint8_t quantity,uint8_t maxq,uint16_t price) ST_GAME_BANKED {
    uint8_t selling=(uint8_t)(dumping==5u || (!dumping && tab_sell));
    uint8_t action=dumping==1u?ST_CTL_DUMP:dumping==2u?ST_CTL_JETTISON:
        dumping==3u?ST_CTL_TAKE:selling?ST_CTL_SELL:ST_CTL_BUY;
    const char *verb=dumping==1u?"Dump":dumping==2u?"Jettison":dumping==3u?"Take":selling?"Sell":"Buy";
    const char *name=dumping==2u && selected==ST_GOOD_CRYSTALS?"Crystals":st_goods[selected].name;
    uint16_t used=st_game_hold(g),bays=st_game_cargo_bays(g),available;
    st_trade_dialog_accent(dumping==1u || dumping==2u || dumping==3u?ST_TRADE_TONE_CAUTION:
        selling?ST_TRADE_TONE_SELL:ST_TRADE_TONE_BUY);
    /* Location from the shared header stays on row 1; no title branding.
     * A full-width heading accommodates every commodity/action name. */
#ifdef ST_UI_FONT_PREVIEW
#ifdef ST_MARKET_TERMINAL_PREVIEW
    st_ui_emphasis_load();
#else
    /* The landed market loads BG0 128..180. Profit, the controls and
     * the quantity illustration all leave those glyphs intact. */
    if(dumping>=2u)st_ui_emphasis_load();
#endif
    st_ui_emphasize_text(0u,0u,dumping>=2u?"Orbit trade":"Market");
    st_ui_emphasize_text(0u,3u,verb);
    st_ui_emphasize_text((uint8_t)(strlen(verb)+2u),3u,name);
    gotoxy((uint8_t)strlen(verb),3u);printf(":");
#else
    gotoxy(0u,0u);printf(dumping>=2u?"Orbit trade":"Market");
    gotoxy(0u,3u);printf("%s: %s",verb,name);
#endif
    gotoxy(12u,0u);printf("Quantity");
    st_trade_panel_art(selected);
    if(dumping==2u){gotoxy(0u,4u);printf("Risk: police record");}
    else if((selected==ST_GOOD_BLASTERS || selected==ST_GOOD_CRYSTALS) &&
        ((!dumping && !tab_sell) || dumping==3u || dumping==4u)){
        gotoxy(0u,4u);printf("Patrol seizure risk");
    }
    trade_number_row(5u,"Price:",price);
    trade_number_row(6u,"Owned:",g->cargo[selected]);
    if(selling)trade_number_row(7u,"Can sell:",maxq);
    else if(dumping==1u)trade_number_row(7u,"Can dump:",maxq);
    else if(dumping==2u)trade_number_row(7u,"Can eject:",maxq);
    else{
        available=dumping==3u || dumping==4u?g->encounter.session.opponent.cargo[selected]:
            g->galaxy.systems[g->current].stock[selected];
        /* Ten-character label plus five digits would touch. Keep at
         * least one blank even at the maximum uint16 stock value. */
        trade_number_row(7u,available>=10000u?"Stock:":"Available:",available);
    }
    trade_number_row(8u,bays>=10000u?"Free:":"Free bays:",used>=bays?0u:bays-used);
    if(!dumping && !tab_sell && g->leave_empty){gotoxy(0u,9u);printf("Leave empty: %u",(unsigned)g->leave_empty);}
    else if(selling && (uint32_t)maxq*price>ST_MAX_CREDITS-g->credits){
        gotoxy(0u,9u);printf("* Credit cap applies");
    }
    st_draw_trade_values(g,selected,selling,quantity,maxq,0u,price);
    if(!selling)st_trade_panel_rule(13u);
    {
        uint8_t help[2u*ST_TEXT_COLUMNS]={0};
        st_text_append(help,0u,"U/D:+/-1 L/R:+/-5");
        st_text_append(help+ST_TEXT_COLUMNS,0u,"Select: Max / 1");
        set_bkg_tiles(0u,14u,ST_TEXT_COLUMNS,2u,help);
    }
    st_ui_action_footer(maxq && quantity?action:ST_CTL_NONE,ST_CTL_CANCEL,4u);
}
