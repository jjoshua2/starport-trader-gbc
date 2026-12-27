/* Native 20-column service confirmation. GPL-2.0-or-later. */
/* Keep all banked dashboard code in spare ROM bank 30, avoiding
 * overflow of bank 2 in both production and the full quest-seed reference.
 * Rare service tips remain in their separate bank-4 module. */
#pragma bank 30
#include "ui_controls.h"
#include "console_art.h"
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include <string.h>
#include "interaction_profile.h"
ST_PROFILE_POINT(hub_scene)
ST_PROFILE_POINT(hub_hud)
ST_PROFILE_POINT(hub_done)

#include "resource_preview.h"
#include "cinematic.h"
#include "yard_preview.h"
#include "service_ui.h"
#include "departure_guidance.h"
#include "crew.h"
#include "personnel_art.h"
#include "galaxy_render.h"
#include "encounter_ui.h"
#include "ui_colors.h"
#include "hangar.h"
#include "encounter_game.h"
#include "hub_landscape.h"
#include "dock_hull.h"
#include "cinematic.h"
#include "condition_gauge.h"
#include "ui_text_row.h"
#ifdef ST_UI_FONT_PREVIEW
#include "ui_font.h"
#endif
/* Fixed decimal places avoid slow 32-bit division on the SM83.
 * Each place takes at most nine subtractions; full uint32_t range. */
static void amount(uint32_t value){
    static const uint32_t places[]={1000000000UL,100000000UL,10000000UL,
        1000000UL,100000UL,10000UL,1000UL,100UL,10UL,1UL};
    uint8_t i,started=0u;
    for(i=0u;i<10u;i++){
        uint32_t place=places[i];
        char digit='0';
        while(value>=place){value-=place;++digit;}
        if(digit!='0'||started||i==9u){putchar(digit);started=1u;}
    }
}
#if defined(ST_ALWAYS_DOUBLE_SPEED) && !defined(ST_VOYAGE_AMOUNT_REFERENCE)
/* Reuse the existing decimal kernel and GBDK console position across
 * banks. The interface accepts only a scalar, never a banked pointer. */
void st_service_print_amount(uint32_t value) ST_GAME_BANKED {amount(value);}
#endif
#ifndef ST_SERVICE_REDRAW_REFERENCE
/* Complete padded fields replace old digits without clearing first.
 * Restrict width where the adjacent cells belong to a gauge or mural. */
static void service_number(uint8_t y,const char *label,uint32_t value){
    uint8_t row[ST_TEXT_COLUMNS]={0};
    st_text_u32(row,st_text_append(row,0u,label),value);
    set_bkg_tiles(0u,y,ST_TEXT_COLUMNS,1u,row);
}
static void service_fraction(uint8_t y,uint8_t width,const char *label,uint16_t value,uint16_t cap){
    uint8_t row[ST_TEXT_COLUMNS]={0},pos;
    pos=st_text_u16(row,st_text_append(row,0u,label),value);
    pos=st_text_append(row,pos,"/");
    st_text_u16(row,pos,cap);
    set_bkg_tiles(0u,y,width,1u,row);
}
#endif
static void ship_feedback_at(uint8_t row,uint8_t status){
    gotoxy(0,row);
    if(status==ST_TRADE_OK)printf("DONE");
    else if(status==ST_TRADE_NO_FUNDS)printf("NOT ENOUGH CREDITS");
    else if(status==ST_TRADE_NO_SPACE)printf("CARGO TOO FULL");
    else if(status==ST_TRADE_NO_SLOT)printf("NO EQUIPMENT SLOTS");
    else if(status==ST_TRADE_DEBT)printf("REPAY DEBT FIRST");
    else if(status==ST_TRADE_UNAVAILABLE)printf("NOT SOLD HERE");
}

/* Shipyard B. BG1: 0..95 bay, 96..167 actions, 168 pointer,
 * 169..188 shortcuts, 189..199 heading, 200..214 labels,
 * 215..231 meters, 232 rule, 233..248 fuel quote.
 * BG0: 192..200 world, 201..210 ship, 211..220 cash, 221..238
 * fractions, 239..254 repair quote. Console and keycaps stay resident.
 * Both independent quotes are rebuilt when cash changes. Cursor input
 * only changes the selected strips and maps the matching quote. */
#include "dry_dock_font.h"
static void yard_strip(uint8_t x,uint8_t y,uint8_t width,uint8_t base,uint8_t attr){
    uint8_t ids[20],i;
    for(i=0u;i<width;i++)ids[i]=base+i;
    set_bkg_tiles(x,y,width,1u,ids);
    fill_bkg_rect_attributes(x,y,width,1u,attr);
    VBK_REG=VBK_TILES;
}

/* Compose the canonical six-pixel glyphs. Normal fields end at the
 * right inset, ship names start at x=3. Blue quotes have a dim rule. */
enum { YARD_WORLD, YARD_NAME, YARD_CASH, YARD_RATIO, YARD_FUEL, YARD_REPAIR };
static void yard_text(uint8_t base,uint8_t width,const uint8_t *text,uint8_t n,uint8_t field){
    uint8_t step=field==YARD_NAME?7u:(field==YARD_WORLD && n<=8u?8u:6u);
    uint8_t inset=field==YARD_WORLD?1u:(field==YARD_RATIO?5u:3u);
    uint8_t tiles[16u*16u],i,r,x,shift,quote=(field==YARD_FUEL || field==YARD_REPAIR);
    uint8_t *dst;
    const uint8_t *glyph;
    uint16_t bits;
    memset(tiles,0,(uint16_t)width<<4);
    x=(quote || field==YARD_NAME)?3u:(uint8_t)(width*8u-inset-n*step);
    while(n-- && x+6u<=width*8u){
        glyph=yard_font+((uint16_t)*text++<<3);
        dst=tiles+((uint16_t)(x&0xf8u)<<1)+1u;
        shift=8u-(x&7u);
        for(r=8u;r;r--){
            bits=(uint16_t)*glyph++<<shift;
            *dst|=(uint8_t)(bits>>8);
            if((uint8_t)bits)dst[16]|=(uint8_t)bits;
            dst+=2u;
        }
        x+=step;
    }
    dst=tiles;
    for(i=0u;i<width;i++){
        if(quote){*dst=0xffu;dst+=16u;}
        else for(r=8u;r;r--){*dst=dst[1];dst+=2u;}
    }
    /* The third slash ends at x=88, one pixel into the world strip.
     * Fuel quote BG1 and hull digits BG0 both start at pattern 233. */
    if(field==YARD_WORLD)tiles[2]|=0x80u;
    VBK_REG=field==YARD_FUEL?VBK_ATTRIBUTES:VBK_TILES;
    set_bkg_data(base,width,tiles);
    VBK_REG=VBK_TILES;
}

static void yard_stat(uint8_t index,uint16_t value,uint16_t cap){
    uint8_t text[ST_TEXT_COLUMNS],n,bar[12],i,fill=0u;
    uint8_t y=2u+index*2u;
    n=st_text_u16(text,0u,value);
    n=st_text_append(text,n,"/");
    n=st_text_u16(text,n,cap);
    yard_text(221u+index*6u,6u,text,n,YARD_RATIO);
    if(cap && value){
        fill=value>=cap?86u:(uint8_t)((value*86u+cap/2u)/cap);
        if(!fill)fill=1u;
    }
    bar[0]=215u+(fill<4u?fill:4u);
    fill=fill<4u?0u:fill-4u;
    for(i=1u;i<11u;i++){
        bar[i]=220u+(fill<8u?fill:8u);
        fill=fill<8u?0u:fill-8u;
    }
    bar[11]=229u+fill;
    set_bkg_tiles(0u,y+1u,12u,1u,bar);
}

static void yard_quote(const STGame *g,uint8_t repair,uint8_t full){
    STServiceQuote q;
    uint8_t text[ST_TEXT_COLUMNS],n;
    uint16_t units;
    st_game_service_quote(g,repair?ST_SERVICE_REPAIR:ST_SERVICE_FUEL,&q);
    units=repair?q.hull:q.fuel;
    if(units){
        n=st_text_append(text,0u,"+");
        n=st_text_u16(text,n,units);
        n=st_text_append(text,n,repair?" hull: ":" fuel: ");
        n=st_text_u32(text,n,repair?q.repair_cost:q.fuel_cost);
        n=st_text_append(text,n," cr");
    }else if(repair)n=st_text_append(text,0u,full?"Hull sound":"Cannot afford repair");
    else n=st_text_append(text,0u,full?"Tank full":"Cannot afford fuel");
    yard_text(repair?239u:233u,16u,text,n,repair?YARD_REPAIR:YARD_FUEL);
}

static void yard_service(const STGame *g,uint8_t feedback){
    uint8_t text[ST_TEXT_COLUMNS],n;
    uint16_t tank=st_game_fuel_tanks(g),hull=st_game_hull_max(g);
    n=st_text_append(text,0u,"Cr ");
    n=st_text_u32(text,n,g->credits);
    yard_text(211u,10u,text,n,YARD_CASH);
    yard_stat(1u,g->fuel,tank);
    yard_stat(2u,g->hull,hull);
    yard_quote(g,0u,g->fuel>=tank);
    yard_quote(g,1u,g->hull>=hull);
    fill_bkg_rect(0u,15u,20u,1u,0u);
    ship_feedback_at(15u,feedback);
}

void st_move_shipyard(uint8_t old,uint8_t selected) ST_GAME_BANKED {
    uint8_t arrow=168u,blank=96u+old*12u;
    if(old!=selected){
        set_bkg_tiles(0u,8u+old,1u,1u,&blank);
        fill_bkg_rect_attributes(0u,8u+old,12u,1u,8u);
        VBK_REG=VBK_TILES;
    }
    set_bkg_tiles(0u,8u+selected,1u,1u,&arrow);
    fill_bkg_rect_attributes(0u,8u+selected,12u,1u,9u);
    VBK_REG=VBK_TILES;
    if(selected<2u)yard_strip(0u,14u,16u,selected?239u:233u,selected?0u:8u);
    else{
        fill_bkg_rect(0u,14u,16u,1u,232u);
        fill_bkg_rect_attributes(0u,14u,16u,1u,8u);
        VBK_REG=VBK_TILES;
    }
}

void st_draw_shipyard_menu(const STGame *g,uint8_t selected,uint8_t feedback,uint8_t item_total,uint8_t retained) ST_GAME_BANKED {
    uint8_t text[ST_TEXT_COLUMNS],n,i;
    st_draw_dry_dock(g->ship_type,retained);
    n=st_text_append(text,0u,st_system_names[g->current]);
    yard_text(192u,9u,text,n,YARD_WORLD);
    n=st_text_append(text,0u,st_shiptypes[g->ship_type].name);
    yard_text(201u,10u,text,n,YARD_NAME);
    yard_strip(0u,0u,11u,189u,9u);
    yard_strip(11u,0u,9u,192u,1u);
    yard_strip(0u,1u,20u,201u,0u);
    for(i=0u;i<3u;i++){
        uint8_t y=2u+i*2u;
        yard_strip(0u,y,5u,200u+i*5u,8u);
        yard_strip(6u,y,6u,221u+i*6u,0u);
        fill_bkg_rect_attributes(0u,y+1u,12u,1u,14u);
        VBK_REG=VBK_TILES;
    }
    yard_stat(0u,st_game_hold(g),st_game_cargo_bays(g));
    for(i=0u;i<item_total;i++)yard_strip(0u,8u+i,12u,96u+i*12u,8u);
    fill_bkg_rect(16u,14u,4u,1u,232u);
    fill_bkg_rect_attributes(16u,14u,4u,1u,8u);
    VBK_REG=VBK_TILES;
    yard_service(g,feedback);
    st_move_shipyard(selected,selected);
    yard_strip(0u,16u,20u,169u,8u);
    st_ui_action_footer(ST_CTL_SELECT,ST_CTL_BACK,7u);
}
#ifndef ST_SERVICE_REDRAW_REFERENCE
void st_refresh_shipyard(const STGame *g,uint8_t selected,uint8_t feedback) ST_GAME_BANKED {
    (void)selected;
    yard_service(g,feedback);
}
#endif
static const char *const skill_names[4]={"Pilot","Fighter","Trader","Engineer"};
/* Owner-selected B: bordered role badges and aligned two-line instruments. */
static const palette_color_t crew_card[4]={
    RGB(1,4,9),RGB(4,10,16),RGB(9,19,25),RGB(20,29,31)
};
static const palette_color_t crew_selected_meter[4]={
    RGB(4,11,17),RGB(10,18,24),RGB(17,31,21),RGB(17,31,21)
};
void st_draw_crew_contracts(const STGame *g,uint8_t selected,uint8_t feedback) ST_GAME_BANKED {
    uint8_t i,j,row,value,remaining,aboard,role,tile,used=st_crew_occupied_berths(g);
    uint8_t cap=st_crew_capacity(g->ship_type);
    st_ui_colors_begin(1u);
    set_bkg_palette(7u,1u,crew_card);
    set_bkg_palette(5u,1u,crew_selected_meter);
    gotoxy(0,0);printf("CREW CONTRACTS");
    st_ui_color_row(0u,ST_UI_HEADING);
    st_ui_color_row(1u,ST_UI_INFO);
    gotoxy(0,3);printf("Berths: %u/%u",(unsigned)used,(unsigned)cap);
    st_ui_color_row(3u,ST_UI_INFO);
    st_personnel_draw_berths(3u,used,cap,ST_UI_INFO);
    gotoxy(0,4);printf("Wages: %u cr/warp",(unsigned)st_crew_wages(g));
    st_ui_color_row(4u,ST_UI_CAUTION);
    st_personnel_load_roles();
    fill_bkg_rect(0u,5u,20u,1u,76u);
    fill_bkg_rect_attributes(0u,5u,20u,1u,0x0fu);
    VBK_REG=VBK_TILES;
    for(i=0u;i<ST_CREW_ROLES;i++){
        row=6u+2u*i;
        value=st_game_effective_skill(g,i);
        aboard=st_crew_has_role(g,i);
        gotoxy(0,row);putchar(i==selected?'>':' ');
        gotoxy(3u,row);printf("%s",skill_names[i]);
        gotoxy(13u,row);printf("%s",aboard?"ABOARD":"Vacant");
        gotoxy(3u,row+1u);printf("Skill");
        gotoxy(value<10u?9u:8u,row+1u);printf("%u",(unsigned)value);
        if(i==selected){
            st_ui_color_row(row,ST_UI_HEADING);
            st_ui_color_row(row+1u,ST_UI_HEADING);
        }
        if(aboard)fill_bkg_rect_attributes(13u,row,6u,1u,i==selected?5u:ST_UI_GOOD);
        role=i==selected?ST_UI_HEADING:7u;
        tile=60u+4u*i;
        VBK_REG=VBK_TILES;
        for(j=0u;j<4u;j++){
            set_bkg_tile_xy(1u+(j&1u),row+(j>>1),tile+j);
            set_bkg_attribute_xy(1u+(j&1u),row+(j>>1),0x08u|role);
        }
        remaining=value;
        role=i==selected?5u:ST_UI_GOOD;
        for(j=0u;j<10u;j++){
            uint8_t n=remaining>=2u?2u:remaining;
            set_bkg_tile_xy(10u+j,row+1u,25u+n);
            set_bkg_attribute_xy(10u+j,row+1u,0x08u|role);
            remaining-=n;
        }
        VBK_REG=VBK_TILES;
    }
    gotoxy(0,15);printf("Current skill: %u",(unsigned)st_game_effective_skill(g,selected));
    st_ui_color_row(15u,ST_UI_INFO);
    ship_feedback_at(16u,feedback);
    if(feedback==ST_TRADE_OK)st_ui_color_row(16u,ST_UI_GOOD);
    else if(feedback!=ST_TRADE_NONE)st_ui_color_row(16u,ST_UI_CAUTION);
    st_ui_action_footer(st_crew_has_role(g,selected)?ST_CTL_DISMISS:ST_CTL_NONE,ST_CTL_BACK,6u);
}

/* Shared slim gauges, bank-0 tiles 204..212; landscape owns bank 1. */
static const palette_color_t dock_selected[4]={
    RGB(4,11,15),RGB(13,22,25),RGB(25,28,27),RGB(31,31,26)
};
static void dock_gauge(uint8_t x,uint8_t row,uint16_t value,uint16_t cap){
    uint8_t band=st_gauge_band(value,cap);
    uint8_t role=band==ST_GAUGE_GREEN?ST_UI_GOOD:band==ST_GAUGE_YELLOW?ST_UI_CAUTION:ST_UI_DANGER;
    set_bkg_palette(role,1u,st_gauge_inks[band]);
    st_gauge_map(x,row,204u,value,cap);
    fill_bkg_rect_attributes(x,row,5u,1u,role);
}
static void dock_status(const STGame *g,uint8_t row){
    set_bkg_data(204u,9u,st_gauge_patterns);
    gotoxy(0,row);putchar('F');
    gotoxy(7,row);putchar('H');
    dock_gauge(1u,row,g->fuel,st_game_fuel_tanks(g));
    dock_gauge(8u,row,g->hull,st_game_hull_max(g));
    VBK_REG=VBK_TILES;
}
static void service_tracks(const STGame *g,const STServiceQuote *q){
    st_resource_track(1u,7u,204u,6u,g->fuel,g->fuel+q->fuel,st_game_fuel_tanks(g));
    st_resource_track(8u,7u,209u,6u,g->hull,g->hull+q->hull,st_game_hull_max(g));
    st_yard_highlight(q->fuel || q->hull?ST_RESTORE:0u);
}
static void dock_screen_begin(void){
    st_ui_colors_begin(1u);
    set_bkg_palette(6u,1u,dock_selected);
    st_console_heading(0u,ST_HEAD_SERVICE);
    st_ui_color_row(0u,ST_UI_HEADING);
    st_ui_color_row(1u,ST_UI_INFO);
    st_console_rule(2u,ST_UI_INFO);
}
static void dock_focus(uint8_t row,uint8_t selected,uint8_t width){
    fill_bkg_rect_attributes(0u,row,width,1u,selected?6u:0u);
    VBK_REG=VBK_TILES;
}
/* Screen-local layout state, never saved: 0 legacy, 1 T7, 2 T0,
 * 3..8 T1..6 in the opt-in full rollout. */
static uint8_t terminal_active;
void st_move_hub_cursor(uint8_t previous,uint8_t selected) ST_GAME_BANKED {
    if(previous==selected)return;
    if(terminal_active){
#ifdef ST_ALL_PORTS_PREVIEW
        if(terminal_active>=3u){
            st_regional_focus(terminal_active-2u,previous,0u);
            st_regional_focus(terminal_active-2u,selected,1u);
            return;
        }
#endif
#ifdef ST_FRONTIER_PREVIEW
        if(terminal_active==2u){
            st_frontier_sign_focus(previous,0u);
            st_frontier_sign_focus(selected,1u);
            return;
        }
#endif
        st_terminal_sign_focus(previous,0u);
        st_terminal_sign_focus(selected,1u);
        return;
    }
    gotoxy(0,st_hub_rows[previous]);putchar(' ');
    gotoxy(0,st_hub_rows[selected]);putchar('>');
    dock_focus(st_hub_rows[previous],0u,12u);
    dock_focus(st_hub_rows[selected],1u,12u);
}
/* A blocked quote can explain the next port action in the optional note
 * row. Always replace the whole row so cursor moves restore its old role. */
static void service_note(const STGame *g,const char *hint){
    uint8_t row[ST_TEXT_COLUMNS]={0};
    st_text_append(row,0u,*hint?hint:
        g->preferences&(ST_PREF_AUTO_FUEL|ST_PREF_AUTO_REPAIR)?"Auto uses surplus":"");
    set_bkg_tiles(0u,11u,ST_TEXT_COLUMNS,1u,row);
    fill_bkg_rect_attributes(0u,11u,ST_TEXT_COLUMNS,1u,*hint?ST_UI_INFO:0u);
    VBK_REG=VBK_TILES;
}
#ifdef ST_SERVICE_REDRAW_REFERENCE
void st_draw_service(const STGame *g,uint8_t choice,uint8_t serviced) ST_GAME_BANKED {
    static const char *const names[]={"REFUEL","REPAIR HULL","FUEL + REPAIR"};
    STServiceQuote q;
    STDepartureGuidance guidance;
    uint8_t i;
    st_game_service_quote(g,choice+1u,&q);
    st_departure_service_guidance(g,choice+1u,&q,&guidance);
    dock_screen_begin();
    gotoxy(0,3);printf("SERVICE SHIP");
    st_ui_color_row(3u,ST_UI_HEADING);
    gotoxy(0,4);printf("Credits: ");amount(g->credits);
    gotoxy(0,5);printf("Fuel: %u/%u",(unsigned)g->fuel,(unsigned)st_game_fuel_tanks(g));
    gotoxy(0,6);printf("Hull: %u/%u",(unsigned)g->hull,(unsigned)st_game_hull_max(g));
    for(i=0u;i<3u;i++){
        gotoxy(0,8u+i);printf("%c %s",choice==i?'>':' ',names[i]);
    }
    service_note(g,guidance.hint);
    gotoxy(0,12);printf("Fuel +%u: ",(unsigned)q.fuel);amount(q.fuel_cost);printf(" cr");
    gotoxy(0,13);printf("Hull +%u: ",(unsigned)q.hull);amount(q.repair_cost);printf(" cr");
    gotoxy(0,14);printf("Total: ");amount(q.fuel_cost+q.repair_cost);printf(" cr");
    gotoxy(0,15);
    if(serviced){
        if(((choice+1u)&ST_SERVICE_FUEL) && g->fuel<st_game_fuel_tanks(g))printf("Partial service");
        else if(((choice+1u)&ST_SERVICE_REPAIR) && g->hull<st_game_hull_max(g))printf("Partial service");
        else printf("Service complete");
    }else if(choice==2u)printf("Fuel, then repairs");
    gotoxy(0,16);
    printf("%s",guidance.reason);
    st_ui_action_footer(q.fuel||q.hull?ST_CTL_CONFIRM:ST_CTL_NONE,ST_CTL_BACK,0x80u);
    st_ui_color_row(4u,ST_UI_INFO);
    st_ui_color_row(14u,ST_UI_INFO);
    if(serviced)st_ui_color_row(15u,ST_UI_GOOD);
    st_ui_color_row(16u,q.fuel||q.hull?ST_UI_INFO:ST_UI_CAUTION);
    gotoxy(0,7);putchar('F');gotoxy(7,7);putchar('H');
    service_tracks(g,&q);
    st_draw_dock_view(g,5u);
    dock_focus(8u+choice,1u,15u);
}

#else
/* The service mural occupies columns 15..19 of rows 5..10. Its owned
 * hull is the static flight silhouette, not the hub's damage artwork;
 * refuel/repair do not change the ship type, scenery or palette 7. */
static void service_status(const STGame *g){
    service_number(4u,"Credits: ",g->credits);
    service_fraction(5u,15u,"Fuel: ",g->fuel,st_game_fuel_tanks(g));
    service_fraction(6u,15u,"Hull: ",g->hull,st_game_hull_max(g));
}
static void service_focus(uint8_t choice){
    uint8_t i;
    for(i=0u;i<3u;i++){
        set_bkg_tile_xy(0u,8u+i,choice==i?'>'-' ':0u);
        dock_focus(8u+i,choice==i,15u);
    }
}
static void service_quote_row(uint8_t *row,const char *prefix,uint16_t units,uint32_t cost){
    uint8_t pos=st_text_u16(row,st_text_append(row,0u,prefix),units);
    pos=st_text_append(row,pos,": ");
    pos=st_text_u32(row,pos,cost);
    st_text_append(row,pos," cr");
}
static uint8_t service_quotes(const STGame *g,uint8_t choice,uint8_t serviced){
    STServiceQuote q;
    STDepartureGuidance guidance;
    uint8_t rows[5u*ST_TEXT_COLUMNS]={0},pos;
    const char *message="";
    st_game_service_quote(g,choice+1u,&q);
    st_departure_service_guidance(g,choice+1u,&q,&guidance);
    service_note(g,guidance.hint);
    service_tracks(g,&q);
    service_quote_row(rows,"Fuel +",q.fuel,q.fuel_cost);
    service_quote_row(rows+20u,"Hull +",q.hull,q.repair_cost);
    pos=st_text_u32(rows+40u,st_text_append(rows+40u,0u,"Total: "),q.fuel_cost+q.repair_cost);
    st_text_append(rows+40u,pos," cr");
    if(serviced){
        if(((choice+1u)&ST_SERVICE_FUEL) && g->fuel<st_game_fuel_tanks(g))message="Partial service";
        else if(((choice+1u)&ST_SERVICE_REPAIR) && g->hull<st_game_hull_max(g))message="Partial service";
        else message="Service complete";
    }else if(choice==2u)message="Fuel, then repairs";
    st_text_append(rows+60u,0u,message);
    st_text_append(rows+80u,0u,guidance.reason);
    set_bkg_tiles(0u,12u,20u,5u,rows);
    /* Explicitly remove the former success accent when the player
     * changes the selection. st_ui_color_row intentionally rejects 0. */
    fill_bkg_rect_attributes(0u,15u,20u,1u,serviced?ST_UI_GOOD:0u);
    VBK_REG=VBK_TILES;
    st_ui_color_row(16u,q.fuel||q.hull?ST_UI_INFO:ST_UI_CAUTION);
    return q.fuel||q.hull;
}
void st_refresh_service(const STGame *g,uint8_t choice,uint8_t serviced,uint8_t changed) ST_GAME_BANKED {
    /* The action cap is resident. Replace its label only, leaving
     * the Back key and the dock mural untouched on cursor moves. */
    uint8_t action[ST_TEXT_COLUMNS]={0};
    if(service_quotes(g,choice,serviced)){
        action[0]=ST_CTL_A_TILE;
        st_text_append(action,2u,"Confirm");
    }
    set_bkg_tiles(0u,17u,9u,1u,action);
    service_focus(choice);
    if(changed)service_status(g);
}
void st_draw_service(const STGame *g,uint8_t choice,uint8_t serviced) ST_GAME_BANKED {
    static const char *const names[]={"REFUEL","REPAIR HULL","FUEL + REPAIR"};
    uint8_t i;
    dock_screen_begin();
    gotoxy(0,3);printf("SERVICE SHIP");
    st_ui_color_row(3u,ST_UI_HEADING);
    service_status(g);
    for(i=0u;i<3u;i++){
        uint8_t row[ST_TEXT_COLUMNS]={0};
        st_text_append(row,2u,names[i]);
        set_bkg_tiles(0u,8u+i,15u,1u,row);
    }
    st_ui_action_footer(service_quotes(g,choice,serviced)?ST_CTL_CONFIRM:ST_CTL_NONE,ST_CTL_BACK,0x80u);
    st_ui_color_row(4u,ST_UI_INFO);
    st_ui_color_row(14u,ST_UI_INFO);
    gotoxy(0,7);putchar('F');gotoxy(7,7);putchar('H');
    st_draw_dock_view(g,5u);
    service_focus(choice);
}
#endif

/* The console font maps ASCII to tile c-' '. Batch each unchanged
 * literal/menu row instead of printf and individual VRAM character writes.
 * Never touch the art's columns: the longest prefixed menu is 12 cells.
 * Numeric fields still use their existing exact formatters. */
static void hub_text_at(uint8_t x,uint8_t row,const char *s,uint8_t menu){
    uint8_t tiles[20],n=0u;
    if(menu){tiles[n++]=menu==2u?'>'-' ':0u;tiles[n++]=0u;}
    while(n<(uint8_t)(20u-x) && *s)tiles[n++]=(uint8_t)(*s++-' ');
    VBK_REG=VBK_TILES;
    set_bkg_tiles(x,row,n,1u,tiles);
}
static void hub_text(uint8_t row,const char *s,uint8_t menu){hub_text_at(0u,row,s,menu);}
/* Three-row instruments: all legal credits (eight digits), uint16 day
 * and cargo capacity fit. Cr is a one-cell original currency ligature.
 * Only condition bars on the port; exact fuel/hull are on service/map.
 * START remains an immediate save shortcut but is no longer advertised. */
static const uint8_t credit_glyph[16]={
    0,0,0x60,0x60,0x80,0x80,0x8a,0x8a,0x8c,0x8c,0x68,0x68,0,0,0,0
};
static void terminal_hud(const STGame *g,uint8_t retained){
#ifdef ST_UI_FONT_PREVIEW
    /* The report installs these same glyphs; the saved-career title
     * preloads them. Neither predecessor's departure overwrites bank 0
     * tiles 128..180. Every other transition reloads them explicitly. */
    if(!(retained&(ST_HUB_RETAIN_SCENE|ST_HUB_RETAIN_EMPHASIS)))st_ui_emphasis_load();
    st_ui_emphasize_text(0u,0u,st_system_names[g->current]);
#else
    (void)retained;
    hub_text_at(0u,0u,st_system_names[g->current],0u);
#endif
#ifdef ST_ACHIEVEMENT_REVIEW
    /* Keep the marker separate from both the port and the day. */
    if(g->career_extension[ST_QUEST_PIN_BYTE]){
        set_bkg_tile_xy(10u,0u,'Q'-' ');
        gotoxy(12u,0u);
        printf(g->days<10000u?"Day %u":"D %u",(unsigned)g->days);
    }else
#endif
    {gotoxy(11u,0u);printf("Day %u",(unsigned)g->days);}
    set_bkg_data(213u,1u,credit_glyph);
    set_bkg_tile_xy(0u,1u,213u);
    gotoxy(1u,1u);amount(g->credits);
    gotoxy(9u,1u);printf("Cargo %u/%u",(unsigned)st_game_hold(g),(unsigned)st_game_cargo_bays(g));
    set_bkg_data(204u,9u,st_gauge_patterns);
    hub_text_at(0u,2u,"FUEL",0u);
    hub_text_at(10u,2u,"HULL",0u);
    dock_gauge(4u,2u,g->fuel,st_game_fuel_tanks(g));
    dock_gauge(14u,2u,g->hull,st_game_hull_max(g));
    /* Owned ship name is precomposited into bank-1 deck tiles. */
#ifdef ST_UI_FONT_PREVIEW
    st_ui_emphasize_text(1u,17u,"SELECT: PORT INFO");
#else
    hub_text_at(1u,17u,"SELECT: PORT INFO",0u);
#endif
}
#ifdef ST_ACHIEVEMENT_REVIEW
void st_restore_hub_header(const STGame *g) ST_GAME_BANKED {
    /* No live VRAM reads or scenery uploads. Palette 5 is unused by the
     * eight terminal maps and the encounter feedback row uses palette 4. */
    st_ui_restore_dark_danger();
    VBK_REG=VBK_TILES;
    fill_bkg_rect_attributes(0u,0u,20u,3u,0u);
    VBK_REG=VBK_TILES;fill_bkg_rect(0u,0u,20u,3u,0u);
    terminal_hud(g,ST_HUB_RETAIN_EMPHASIS);
}
#endif
/* Transient UI only. A held key from the encounter does not dismiss it. */
#define HUB_NOTICE_FRAMES 180u
uint8_t st_hub_notice_frames;
static void restore_landscape(uint8_t notice_only){
#ifdef ST_ALL_PORTS_PREVIEW
    if(terminal_active>=3u)st_regional_restore(terminal_active-2u,notice_only);
    else
#endif
#ifdef ST_FRONTIER_PREVIEW
    if(terminal_active==2u)st_restore_frontier_landscape(notice_only);
    else
#endif
    st_restore_terminal_landscape(notice_only);
}
void st_clear_hub_notice(void) ST_GAME_BANKED {
    st_hub_notice_frames=0u;
    if(terminal_active)restore_landscape(1u);
    else fill_bkg_rect(0u,ST_HUB_NOTICE_ROW,20u,1u,0u);
}
void st_hub_launch_hint(void) ST_GAME_BANKED {
    /* Only on the first landing of a new career. Reopening a menu on
     * day zero must not replace a dismissed message with another one. */
    if(!terminal_active || st_hub_notice_frames)return;
    fill_bkg_rect_attributes(0u,ST_HUB_NOTICE_ROW,20u,1u,ST_UI_CAUTION);
    hub_text_at(0u,ST_HUB_NOTICE_ROW,"L: Market  R: Galaxy",0u);
    st_hub_notice_frames=HUB_NOTICE_FRAMES;
}
static void hub_notice(uint8_t feedback){
    uint8_t width=st_draw_encounter_notice(feedback,ST_HUB_NOTICE_ROW);
    st_hub_notice_frames=width?HUB_NOTICE_FRAMES:0u;
    if(width && terminal_active){
        /* Only the printed cells switch from scenery to console glyphs. */
        fill_bkg_rect_attributes(0u,ST_HUB_NOTICE_ROW,width,1u,ST_UI_CAUTION);
        VBK_REG=VBK_TILES;
    }
}
/* Bank the hub renderer separately to leave room for new controller paths. */
void st_draw_hub(const STGame *g,uint8_t selected,uint8_t feedback,uint8_t retained) ST_GAME_BANKED {
    static const char *const names[]={"MARKET","NAVIGATOR","SHIPYARD","SERVICE","BANK","CAREER"};
    uint8_t i;
    terminal_active=ST_HUB_FULL_SCENE(g->galaxy.systems[g->current].market.tech);
#ifdef ST_FRONTIER_PREVIEW
    if(g->galaxy.systems[g->current].market.tech==0u)terminal_active=2u;
#endif
#ifdef ST_ALL_PORTS_PREVIEW
    if(g->galaxy.systems[g->current].market.tech>=1u && g->galaxy.systems[g->current].market.tech<=6u)
        terminal_active=g->galaxy.systems[g->current].market.tech+2u;
#endif
    if(terminal_active){
        st_ui_colors_begin(1u);
        /* Controller grants retention only after an audited same-port
         * path preserving the bank-1 scenery and owned hull. Restore
         * complete maps and palettes; all other paths upload patterns. */
        if(retained&ST_HUB_RETAIN_SCENE)restore_landscape(0u);
        else st_draw_dock_view(g,7u);
        ST_PROFILE_MARK(hub_scene);
        terminal_hud(g,retained);
        ST_PROFILE_MARK(hub_hud);
        hub_notice(feedback);
#ifdef ST_ALL_PORTS_PREVIEW
        if(terminal_active>=3u)st_regional_focus(terminal_active-2u,selected,1u);
        else
#endif
#ifdef ST_FRONTIER_PREVIEW
        if(terminal_active==2u)st_frontier_sign_focus(selected,1u);
        else
#endif
        st_terminal_sign_focus(selected,1u);
        st_dock_fire_begin(g->ship_type,g->hull,st_game_hull_max(g),
            st_cinematic_reduced_motion());
        ST_PROFILE_MARK(hub_done);
        return;
    }
    dock_screen_begin();
    gotoxy(0,3);printf("Credits: ");amount(g->credits);
    gotoxy(0,4);printf("Day %u Fuel %u/%u",(unsigned)g->days,(unsigned)g->fuel,(unsigned)st_game_fuel_tanks(g));
    gotoxy(0,5);printf("%s %u/%u bays",g->ship_type==ST_SHIP_GRASSHOPPER?"Grasshop.":st_shiptypes[g->ship_type].name,(unsigned)st_game_hold(g),(unsigned)st_game_cargo_bays(g));
    hub_notice(feedback);
    for(i=0u;i<sizeof(st_hub_rows);++i)
        hub_text(st_hub_rows[i],names[i],i==selected?2u:1u);
    hub_text(8u,"L:MKT R:MAP",0u);
    hub_text(16u,"B:MAP HOLD ST:TITLE",0u);
    hub_text(17u,"START:SAVE SEL:INFO",0u);
    st_ui_color_row(3u,ST_UI_INFO);
    st_ui_color_row(8u,ST_UI_INFO);
    dock_status(g,2u);
    st_draw_dock_view(g,7u);
    dock_focus(st_hub_rows[selected],1u,12u);
}

