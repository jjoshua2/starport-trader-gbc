/* Native destination price estimates; original public-information and
 * offer-marker rules unchanged. GPL-2.0-or-later. */
#ifdef __SDCC
#pragma bank 24
#endif
#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>
#include "galaxy_render.h"
#include "trade_render.h"
#include "port_ui.h"
#include "ui_text_row.h"
#include "ui_colors.h"
#include "ui_controls.h"

static const palette_color_t price_inks[2][4]={
    {RGB(1,4,9),RGB(7,13,19),RGB(20,23,25),RGB(31,29,22)},
    {RGB(5,11,19),RGB(10,17,24),RGB(19,26,30),RGB(31,30,25)}
};
static void publish(uint8_t y,const uint8_t *row){
    set_bkg_tiles(0u,y,20u,1u,row);
}
static void label(uint8_t y,const char *s){
    uint8_t row[20]={0};
    st_text_append(row,0u,s);publish(y,row);
}
static void heading(uint8_t y){
    fill_bkg_rect_attributes(0u,y,20u,1u,1u);VBK_REG=VBK_TILES;
}
/* Prices are uint16_t and the difference of two uint16_t quotes
 * fits a signed 32-bit temporary and five magnitude glyphs. */
static void right_value(uint8_t *row,int32_t value,uint8_t signed_value){
    uint8_t digits[20],n,i;
    uint16_t magnitude=(uint16_t)(value<0?-value:value);
    n=st_text_u16(digits,0u,magnitude);
    for(i=0u;i<n;i++)row[20u-n+i]=digits[i];
    if(value<0)row[19u-n]='-'-' ';
    else if(signed_value && value)row[19u-n]='+'-' ';
}
void st_draw_average_prices(const STGame *g,uint8_t target,uint8_t difference) ST_RENDER_BANKED {
    uint8_t good,n,row[20]={0};
    const uint16_t *local=g->buy_price;
    uint16_t price;
    VBK_REG=VBK_TILES;
    set_bkg_palette(0u,2u,price_inks[0]);
    st_ui_colors_claim();
    label(0u,"TRADE ESTIMATES");
    n=st_text_append(row,0u,"From: ");
    st_text_append(row,n,st_system_names[g->current]);publish(1u,row);
    memset(row,0,sizeof(row));n=st_text_append(row,0u,"AVG: ");
    st_text_append(row,n,st_system_names[target]);publish(2u,row);heading(2u);
    if(st_game_visited(g,target))st_draw_resource_line(3u,g->galaxy.systems[target].market.resource);
    else label(3u,"Resources unknown");
    label(4u,difference?"Vs local buy (est.)":"Average price (est.)");
    heading(4u);
    for(good=0u;good<ST_GOODS;good++){
        price=st_game_average_price(g,target,good);
        memset(row,0,sizeof(row));
        if(price>local[good] && local[good] &&
           g->galaxy.systems[g->current].stock[good])row[0]='*'-' ';
        st_text_append(row,2u,good==ST_GOOD_CRYSTALS?"Crystals":st_goods[good].name);
        if(!price || (difference && !local[good]))st_text_append(row,17u,"---");
        else right_value(row,(int32_t)price-(difference?local[good]:0u),difference);
        publish(5u+good,row);
    }
    st_draw_average_icons();
    label(15u,"* Buy below average");
    heading(15u);
    memset(row,0,sizeof(row));st_text_append(row,0u,"Free bays:");
    right_value(row,(int32_t)(st_game_cargo_bays(g)-st_game_hold(g)),0u);
    publish(16u,row);
    st_ui_action_footer(difference?ST_CTL_PRICES:ST_CTL_COMPARE,ST_CTL_BACK,7u);
}
