/* Native 20-column service confirmation. GPL-2.0-or-later. */
/* Keep all banked dashboard code in spare ROM bank 30, avoiding
 * overflow of bank 2 in both production and the full quest-seed reference.
 * Rare service tips remain in their separate bank-4 module. */
#pragma bank 30
#include "ui_controls.h"
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include <string.h>
#include "interaction_profile.h"
ST_PROFILE_POINT(hub_scene)
ST_PROFILE_POINT(hub_hud)
ST_PROFILE_POINT(hub_done)

#include "service_ui.h"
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
#ifndef ST_SERVICE_REDRAW_REFERENCE
#include "ui_text_row.h"
#endif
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
static void shipyard_values(const STGame *g){
    service_number(3u,"Credits: ",g->credits);
    service_fraction(4u,12u,"Cargo ",st_game_hold(g),st_game_cargo_bays(g));
    service_fraction(5u,12u,"Fuel  ",g->fuel,st_game_fuel_tanks(g));
    service_fraction(6u,12u,"Hull ",g->hull,st_game_hull_max(g));
    st_draw_ship_gauges(g);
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

static void ship_feedback_line(uint8_t status){ship_feedback_at(15u,status);}

static const char *const skill_names[4]={"Pilot","Fighter","Trader","Engineer"};
static const char *const ship_actions[ST_SHIPYARD_ACTION_COUNT]={"FILL FUEL","REPAIR HULL","BUY SHIP","BUY EQUIPMENT","SELL EQUIPMENT","CREW"};
/* The controller passes only WRAM state and scalar selections. Keep these
 * complete renderers in bank 30, not the near-full controller bank 5. */
void st_draw_shipyard_menu(const STGame *g,uint8_t selected,uint8_t feedback,uint8_t item_total) ST_GAME_BANKED {
    const STShipType *ship=&st_shiptypes[g->ship_type];
    uint8_t i;
    gotoxy(0,2);printf("%s SHIPYARD",ship->name);
#ifdef ST_SERVICE_REDRAW_REFERENCE
    gotoxy(0,3);printf("Credits: ");amount(g->credits);
    gotoxy(0,4);printf("Cargo %u/%u",(unsigned)st_game_hold(g),(unsigned)st_game_cargo_bays(g));
    gotoxy(0,5);printf("Fuel  %u/%u",(unsigned)g->fuel,(unsigned)st_game_fuel_tanks(g));
    gotoxy(0,6);printf("Hull %u/%u",(unsigned)g->hull,(unsigned)st_game_hull_max(g));
    st_draw_ship_gauges(g);
#else
    shipyard_values(g);
#endif
    for(i=0;i<item_total;i++){
        gotoxy(0,(uint8_t)(8u+i));
        printf("%c%s",selected==i?'>':' ',ship_actions[i]);
    }
    st_draw_ship_service_hint(g,selected);
    ship_feedback_line(feedback);
    gotoxy(0,16);printf("R: SERVICE SEL: GEAR");
    st_ui_action_footer(ST_CTL_SELECT,ST_CTL_BACK,6u);
}
#ifndef ST_SERVICE_REDRAW_REFERENCE
/* Same shipyard, after a direct fuel/repair command; the menu, header,
 * cursor and palette remain valid. Modal tips still use the full draw. */
void st_refresh_shipyard(const STGame *g,uint8_t selected,uint8_t feedback) ST_GAME_BANKED {
    shipyard_values(g);
    st_draw_ship_service_hint(g,selected);
    fill_bkg_rect(0u,15u,20u,1u,0u);
    ship_feedback_line(feedback);
}
#endif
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

void st_draw_ship_service_hint(const STGame *g,uint8_t choice) ST_GAME_BANKED {
    STServiceQuote q;
    fill_bkg_rect(0,14,20,1,0u);
    if(choice>1u)return;
    st_game_service_quote(g,choice+1u,&q);
    gotoxy(0,14);
    if(choice==0u){
        if(!q.fuel){printf(g->fuel>=st_game_fuel_tanks(g)?"Tank full":"Cannot afford fuel");return;}
        printf("+%u fuel: ",(unsigned)q.fuel);amount(q.fuel_cost);
    }else{
        if(!q.hull){printf(g->hull>=st_game_hull_max(g)?"Hull sound":"Cannot afford repair");return;}
        printf("+%u hull: ",(unsigned)q.hull);amount(q.repair_cost);
    }
    printf(" cr");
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
static void dock_screen_begin(void){
    st_ui_colors_begin(1u);
    set_bkg_palette(6u,1u,dock_selected);
    st_ui_color_row(0u,ST_UI_HEADING);
    st_ui_color_row(17u,ST_UI_HEADING);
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
#ifdef ST_SERVICE_REDRAW_REFERENCE
void st_draw_service(const STGame *g,uint8_t choice,uint8_t serviced) ST_GAME_BANKED {
    static const char *const names[]={"REFUEL","REPAIR HULL","FUEL + REPAIR"};
    STServiceQuote q;
    uint8_t i;
    st_game_service_quote(g,choice+1u,&q);
    dock_screen_begin();
    gotoxy(0,3);printf("SERVICE SHIP");
    st_ui_color_row(3u,ST_UI_HEADING);
    gotoxy(0,4);printf("Credits: ");amount(g->credits);
    gotoxy(0,5);printf("Fuel: %u/%u",(unsigned)g->fuel,(unsigned)st_game_fuel_tanks(g));
    gotoxy(0,6);printf("Hull: %u/%u",(unsigned)g->hull,(unsigned)st_game_hull_max(g));
    for(i=0u;i<3u;i++){
        gotoxy(0,8u+i);printf("%c %s",choice==i?'>':' ',names[i]);
    }
    if(g->preferences&(ST_PREF_AUTO_FUEL|ST_PREF_AUTO_REPAIR)){
        gotoxy(0,11);printf("Auto uses surplus");
    }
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
    if(q.fuel||q.hull)printf("A: CONFIRM SERVICE");
    else if(g->fuel>=st_game_fuel_tanks(g)&&g->hull>=st_game_hull_max(g))printf("Ship fully serviced");
    else printf("No selected service");
    st_ui_action_footer(ST_CTL_NONE,ST_CTL_BACK,0x81u);
    st_ui_color_row(4u,ST_UI_INFO);
    st_ui_color_row(14u,ST_UI_INFO);
    if(serviced)st_ui_color_row(15u,ST_UI_GOOD);
    st_ui_color_row(16u,q.fuel||q.hull?ST_UI_GOOD:ST_UI_CAUTION);
    dock_status(g,7u);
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
static void service_quotes(const STGame *g,uint8_t choice,uint8_t serviced){
    STServiceQuote q;
    uint8_t rows[5u*ST_TEXT_COLUMNS]={0},pos;
    const char *message="";
    st_game_service_quote(g,choice+1u,&q);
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
    st_text_append(rows+80u,0u,q.fuel||q.hull?"A: CONFIRM SERVICE":
        g->fuel>=st_game_fuel_tanks(g)&&g->hull>=st_game_hull_max(g)?"Ship fully serviced":"No selected service");
    set_bkg_tiles(0u,12u,20u,5u,rows);
    /* Explicitly remove the former success accent when the player
     * changes the selection. st_ui_color_row intentionally rejects 0. */
    fill_bkg_rect_attributes(0u,15u,20u,1u,serviced?ST_UI_GOOD:0u);
    VBK_REG=VBK_TILES;
    st_ui_color_row(16u,q.fuel||q.hull?ST_UI_GOOD:ST_UI_CAUTION);
}
void st_refresh_service(const STGame *g,uint8_t choice,uint8_t serviced,uint8_t changed) ST_GAME_BANKED {
    service_quotes(g,choice,serviced);
    service_focus(choice);
    if(changed){
        service_status(g);
        /* Gauge bands temporarily replace shared semantic palettes 3..5.
         * Restore their baseline colors before painting the new bands:
         * the caution row must not inherit an unused previous yellow
         * gauge after a repair/refuel crosses the threshold. This does
         * not alter the resident dock palette (7) or focus palette (6). */
        st_ui_colors_begin(1u);
        /* The gauge glyphs and labels are already resident. */
        dock_gauge(1u,7u,g->fuel,st_game_fuel_tanks(g));
        dock_gauge(8u,7u,g->hull,st_game_hull_max(g));
        VBK_REG=VBK_TILES;
    }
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
    if(g->preferences&(ST_PREF_AUTO_FUEL|ST_PREF_AUTO_REPAIR)){
        gotoxy(0,11);printf("Auto uses surplus");
    }
    service_quotes(g,choice,serviced);
    st_ui_action_footer(ST_CTL_NONE,ST_CTL_BACK,0x81u);
    st_ui_color_row(4u,ST_UI_INFO);
    st_ui_color_row(14u,ST_UI_INFO);
    dock_status(g,7u);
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
    gotoxy(11u,0u);printf("Day %u",(unsigned)g->days);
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
/* Bank the hub renderer separately to leave room for new controller paths. */
void st_draw_hub(const STGame *g,uint8_t selected,uint8_t feedback,uint8_t retained) ST_GAME_BANKED {
    static const char *const names[]={"MARKET","GALAXY MAP","SHIPYARD","SERVICE","BANK","CAREER"};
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
        if(retained&ST_HUB_RETAIN_SCENE){
#ifdef ST_ALL_PORTS_PREVIEW
            if(terminal_active>=3u)st_regional_restore(terminal_active-2u);
            else
#endif
#ifdef ST_FRONTIER_PREVIEW
            if(terminal_active==2u)st_restore_frontier_landscape();
            else
#endif
            st_restore_terminal_landscape();
        }else st_draw_dock_view(g,7u);
        ST_PROFILE_MARK(hub_scene);
        terminal_hud(g,retained);
        ST_PROFILE_MARK(hub_hud);
        if(feedback!=ST_ENC_OUTCOME_ADVANCED && feedback!=ST_ENC_OUTCOME_STILL_FIGHTING){
            fill_bkg_rect(0u,6u,20u,1u,0u);
            fill_bkg_rect_attributes(0u,6u,20u,1u,ST_UI_CAUTION);
            VBK_REG=VBK_TILES;
        }
        st_draw_encounter_notice(feedback,6u);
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
    st_draw_encounter_notice(feedback,6u);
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

