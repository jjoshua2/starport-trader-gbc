/* Native navigation confirmation terminal. Travel rules, map selection,
 * cache and controller are deliberately unchanged. GPL-2.0-or-later. */
#ifdef __SDCC
#pragma bank 21 /* Keep bank 24 for packed quest log and arrival vista. */
#endif
#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>
#include "galaxy_render.h"
#include "map_projection.h"
#include "departure_guidance.h"
#include "cargo_quests.h"
#include "ui_colors.h"
#include "ui_controls.h"
#include "ui_text_row.h"
#include "resource_preview.h"
#include "cinematic.h"
#include "yard_preview.h"
#include "scenario_rules.h"
#include "public_activity.h"
#include "interaction_profile.h"
ST_PROFILE_POINT(warp_rules)
ST_PROFILE_POINT(warp_target)
ST_PROFILE_POINT(warp_gauge)
ST_PROFILE_POINT(warp_done)

#define VOYAGE_RULE 208u
#define POD_REMINDER_CREDITS 20000UL
#define VOYAGE_GAUGE 212u
static const palette_color_t base[4]={RGB(1,4,9),RGB(3,14,17),RGB(8,22,23),RGB(27,31,28)};
static const uint8_t rule[16]={0,0,0,0,0,0,0,255,0,0,0,0,0,0,0,0};
static void publish(uint8_t y,const uint8_t *row){
    set_bkg_tiles(0u,y,20u,1u,row);
}
static void label(uint8_t y,const char *s){
    uint8_t row[20]={0};
    st_text_append(row,0u,s);publish(y,row);
}
static void append_number(uint8_t *row,uint32_t n,uint8_t suffix){
    uint8_t digits[20],i,count=st_text_u32(digits,0u,n);
    for(i=0u;i<count;i++)row[20u-suffix-count+i]=digits[i];
}
static void number(uint8_t y,const char *s,uint32_t n){
    uint8_t row[20]={0};
    st_text_append(row,0u,s);append_number(row,n,0u);publish(y,row);
}
static void divider(uint8_t y){
    fill_bkg_rect(0u,y,20u,1u,VOYAGE_RULE);
    st_ui_color_row(y,ST_UI_INFO);
}
static const char *warning(uint8_t status){
    if(status==ST_TRAVEL_DEBT_LIMIT)return "DEBT LIMIT: NO WARP";
    if(status==ST_TRAVEL_NO_FUNDS)return "CANT PAY TRIP COSTS";
    if(status==ST_TRAVEL_WILD_UNARMED)return "WILD NEEDS BEAM";
    return "TRAVEL UNAVAILABLE";
}
void st_draw_warp_confirm(const STGame *g,uint8_t target,uint8_t jump,uint8_t error) ST_RENDER_BANKED {
    const STSystem *world=&g->galaxy.systems[target];
    const STPolitics *government=&st_politics[world->market.politics];
    uint32_t services=st_game_next_service_cost(g);
    STVoyagePreview preview;
    uint8_t row[20]={0},n,i,worlds[ST_MAP_QUEST_MAX],known=0u;
    uint8_t wormhole=st_is_wormhole_route(&g->galaxy,g->current,target);
    uint8_t dist=st_travel_distance(&g->galaxy.systems[g->current],world);
    uint8_t capacity=st_game_fuel_tanks(g),shown_error,action;
    uint8_t police=government->police,pirates=government->pirates;
    uint8_t blasters=g->cargo[ST_GOOD_BLASTERS] && !government->blasters_ok;
    uint8_t crystals=g->cargo[ST_GOOD_CRYSTALS] && !government->crystals_ok;
#ifdef ST_ACHIEVEMENT_REVIEW
    police=st_scenario_police(g->galaxy.scenario,police);
    pirates=st_scenario_pirates(g->galaxy.scenario,pirates);
#endif
    st_map_voyage_preview(g,target,jump,&preview);
    shown_error=error!=ST_TRADE_OK?error:preview.status;
    /* A can still perform the explicitly requested passenger dismissal.
     * No A action is advertised when even that preflight cannot succeed. */
    action=shown_error==ST_TRADE_OK?(jump?ST_CTL_JUMP:ST_CTL_WARP):
        error==ST_TRAVEL_WILD_UNARMED && preview.status==ST_TRADE_OK?ST_CTL_LEAVE:ST_CTL_NONE;
    ST_PROFILE_MARK(warp_rules);
    st_ui_colors_begin(1u);
    set_bkg_palette(0u,1u,base);
    VBK_REG=VBK_TILES;
    set_bkg_data(VOYAGE_RULE,1u,rule);
    st_text_append(row,0u,"NAVIGATOR");
    n=st_text_u16(row,target>=99u?13u:target>=9u?14u:15u,(uint16_t)target+1u);
    st_text_append(row,n,"/120");publish(0u,row);
    st_ui_color_row(0u,ST_UI_HEADING);
    /* Market restrictions are not exemptions from orbital inspections.
     * Only a banned good actually aboard replaces the redundant origin. */
    if(blasters || crystals){
        label(1u,blasters && crystals?"Market ban: Blasters":"Cargo market ban:");
        label(2u,blasters && crystals?"Also: Alien Crystals":blasters?"Blasters":"Alien Crystals");
        st_ui_color_row(1u,ST_UI_DANGER);st_ui_color_row(2u,ST_UI_DANGER);
    }else{
        memset(row,0,sizeof(row));n=st_text_append(row,0u,"From: ");
        st_text_append(row,n,st_system_names[g->current]);publish(1u,row);
        divider(2u);
    }
    memset(row,0,sizeof(row));n=st_text_append(row,0u,"Target: ");
    st_text_append(row,n,st_system_names[target]);publish(3u,row);st_ui_color_row(3u,ST_UI_HEADING);
    /* The longest public government name plus T# fits 19 cells. Use the
     * redundant origin/ID space for two baseline descriptions; do not
     * expose remote market status, stock, resources or contact rolls. */
    memset(row,0,sizeof(row));n=st_text_append(row,0u,"T");
    n=st_text_u16(row,n,world->market.tech);
    n=st_text_append(row,n," ");st_text_append(row,n,government->name);publish(4u,row);
    label(5u,"Police/Pirates base");st_ui_color_row(5u,ST_UI_HEADING);
    memset(row,0,sizeof(row));st_text_u16(row,0u,police);
    st_text_append(row,2u,st_public_activity[police]);
    st_text_u16(row,10u,pirates);st_text_append(row,12u,st_public_activity[pirates]);publish(6u,row);
    fill_bkg_rect_attributes(0u,6u,10u,1u,ST_UI_INFO);
    fill_bkg_rect_attributes(10u,6u,10u,1u,pirates>=5u?ST_UI_DANGER:pirates?ST_UI_CAUTION:ST_UI_GOOD);
    VBK_REG=VBK_TILES;
    n=st_map_quest_targets(g,worlds);
    for(i=0u;i<n;i++)if(worlds[i]==target){known=1u;break;}
    ST_PROFILE_MARK(warp_target);
    number(7u,"Distance:",dist);
    memset(row,0,sizeof(row));n=st_text_append(row,0u,"Fuel: ");
    i=g->fuel;
    n=st_text_u16(row,n,i);
    if(action!=ST_CTL_NONE && !jump && !wormhole && dist && dist<=i){
        i-=dist;row[n++]='>'-' ';n=st_text_u16(row,n,i);
    }
    row[n++]='/'-' ';st_text_u16(row,n,capacity);
    publish(8u,row);st_ui_color_row(8u,ST_UI_INFO);
    set_bkg_palette(6u,1u,base);
    st_resource_track(15u,8u,VOYAGE_GAUGE,6u,g->fuel,i,capacity);
    if(i!=g->fuel)st_yard_highlight(ST_BURN);
    if(jump)label(9u,"No fuel or time cost");
    else if(wormhole){
        memset(row,0,sizeof(row));st_text_append(row,0u,"Wormhole:");
        append_number(row,(uint32_t)25u*st_game_fuel_cost(g),3u);
        st_text_append(row,17u," cr");publish(9u,row);
    }else number(9u,"Fuel cost:",dist);
    ST_PROFILE_MARK(warp_gauge);
    label(10u,known?"KNOWN QUEST TARGET":"VOYAGE COSTS");
    st_ui_color_row(10u,known?ST_UI_CAUTION:ST_UI_HEADING);
    /* A rejected preflight has no actual charge yet. Display its exact
     * minimum cash requirement instead of a misleading zero charge.
     * The debt warning remains independent of whether cash is sufficient. */
    if(preview.status!=ST_TRADE_OK || jump)
        number(11u,"Need cash:",preview.required_cash);
    else
        number(11u,preview.cash_paid>9999999UL?"Charge:":"Cash charge:",preview.cash_paid);
    st_ui_color_row(11u,preview.status==ST_TRAVEL_NO_FUNDS?ST_UI_DANGER:ST_UI_INFO);
    if(services)number(12u,jump?"Reserve:":"Crew/cover:",services);
#ifdef ST_ACHIEVEMENT_REVIEW
    else if(!g->services.escape_pod && g->credits>=POD_REMINDER_CREDITS){
        label(12u,"No pod: Bank > Right");
        st_ui_color_row(12u,ST_UI_CAUTION);
    }
#endif
    if(shown_error!=ST_TRADE_OK){
        label(13u,warning(shown_error));st_ui_color_row(13u,ST_UI_DANGER);
    }else if(!jump && preview.interest){
        number(13u,"Interest:",preview.interest);st_ui_color_row(13u,ST_UI_CAUTION);
    }
    if(preview.status==ST_TRADE_OK){
        if(preview.debt_added){number(14u,"Debt added:",preview.debt_added);st_ui_color_row(14u,ST_UI_CAUTION);}
        else if(jump){number(14u,"Cash charge:",0u);st_ui_color_row(14u,ST_UI_INFO);}
        else {number(14u,"After fees:",g->credits-preview.cash_paid);st_ui_color_row(14u,ST_UI_INFO);}
    }else if(shown_error!=preview.status){
        label(14u,warning(preview.status));st_ui_color_row(14u,ST_UI_DANGER);
    }else{
        char hint[ST_GUIDANCE_COLUMNS+1u];
        st_departure_voyage_hint(g,preview.status,preview.required_cash,hint);
        label(14u,hint);st_ui_color_row(14u,ST_UI_INFO);
    }
    if(action==ST_CTL_WARP && st_reactor_warp_warning(g,jump)){
        label(15u,"MELTDOWN THIS WARP!");
        st_ui_color_row(15u,ST_UI_DANGER);
    }else label(15u,action==ST_CTL_LEAVE?"Leave Wild behind?":action==ST_CTL_NONE?"Voyage blocked":jump?"Use singularity?":"Confirm voyage?");
    if(action==ST_CTL_LEAVE && st_reactor_warp_warning(g,jump)){
        label(16u,"MELTDOWN THIS WARP!");
        st_ui_color_row(16u,ST_UI_DANGER);
    }else label(16u,"SELECT: AVG PRICES");
    st_ui_action_footer(action,ST_CTL_BACK,7u);
    ST_PROFILE_MARK(warp_done);
}
