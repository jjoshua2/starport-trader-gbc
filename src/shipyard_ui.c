/* Ship offers use the same model, art and quote on all three panels.
 * GPL-2.0-or-later. */
#pragma bank 15
#include <gb/gb.h>
#include <gb/cgb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include <string.h>
#include "ship_showcase.h"
#include "shipyard_ui.h"
#include "crew.h"
#include "cargo_quests.h"
#include "ui_colors.h"
#include "ui_controls.h"
#include "ui_text_row.h"

static void ledger(uint8_t y,const char *label,uint32_t amount,uint8_t role){
    uint8_t row[20]={0},digits[20],n=st_text_u32(digits,0u,amount);
    st_text_append(row,1u,label);
    memcpy(row+19u-n,digits,n);
    set_bkg_tiles(0u,y,20u,1u,row);
    if(role)st_ui_color_row(y,role);
}

static void metric(uint8_t x,uint16_t value,uint16_t base,uint8_t compare){
    uint8_t role=0u;
    if(compare){
        role=value>base?ST_UI_GOOD:value<base?ST_UI_CAUTION:ST_UI_INFO;
        value=value>=base?value-base:base-value;
        fill_bkg_rect_attributes(x,11u,6u,1u,role);
        VBK_REG=VBK_TILES;
    }
    gotoxy(x+(value>=100u?1u:2u),11u);
    if(compare && value)putchar(role==ST_UI_GOOD?'+':'-');
    printf("%u",(unsigned)value);
}

static void specs(const STGame *g,const STShipType *s,uint8_t hull,uint8_t compare){
    const STShipType *base=&st_shiptypes[g->ship_type];
    gotoxy(1u,10u);printf("CARGO");gotoxy(8u,10u);printf("FUEL");gotoxy(15u,10u);printf("HULL");
#ifdef ST_ACHIEVEMENT_REVIEW
    if(st_game_has_gadget(g,F_CRADLE)){
        uint8_t slot,kept=0u,bays=s->cargo_bays;
        for(slot=0u;slot<ST_SLOTS && kept<s->gadget_slots;slot++){
            int8_t id=g->gadget[slot];
            if(id==F_CRADLE){bays-=2u;break;}
            if(id==ST_GADGET_FUEL_COMPACTOR || id>=F_SURVEY)++kept;
        }
        metric(0u,bays,base->cargo_bays-2u,compare);
    }else
#endif
    metric(0u,s->cargo_bays,base->cargo_bays,compare);
    metric(7u,s->fuel_tanks,base->fuel_tanks,compare);
    metric(14u,s->hull_strength,base->hull_strength,compare);
    gotoxy(0u,12u);
    if(compare){
        printf("%u cr/fuel  Need T%u",(unsigned)s->fuel_cost,(unsigned)s->min_tech);
    }else{
        printf("W:%u S:%u G:%u Crew:%u",(unsigned)s->weapon_slots,
            (unsigned)s->shield_slots,(unsigned)s->gadget_slots,(unsigned)st_crew_capacity(hull));
    }
    st_ui_color_row(12u,ST_UI_INFO);
}

/* The player may keep only the rare items that fit the next hull.
 * Mark forced sales separately from deliberate choices. */
static void transfers(const STGame *g,uint8_t hull,uint8_t owned,uint8_t available,uint8_t keep){
    static const char *const names[]={"Morgan's laser","Lightning shield","Fuel compactor"};
    static const char *const compact[]={"Morgan laser","Lightning","Fuel comp."};
    uint8_t i,bit=1u,y=10u;
    for(i=0u;i<3u;i++,bit<<=1u)if(owned&bit){
        uint8_t count=st_game_ship_transfer_count(g,g->ship_type,i);
        uint8_t row[20]={0},choice[8],n=0u,x;
        const char *name=names[i];
        if(!(available&bit))n=st_text_append(choice,0u,"NO SLOT");
        else if(!(keep&bit))n=st_text_append(choice,0u,"SELL");
        else if(count>1u){
            n=st_text_append(choice,0u,"KEEP ");
            choice[n++]=(uint8_t)(st_game_ship_transfer_count(g,hull,i)+'0'-' ');
            choice[n++]='/'-' ';choice[n++]=(uint8_t)(count+'0'-' ');
        }else n=st_text_append(choice,0u,"KEEP");
        x=20u-n;
        /* Keep a whole blank cell between the item and its outcome.
         * Lightning is the unique shield name; compact only to preserve
         * that gap beside KEEP/SELL, retained counts or NO SLOT. */
        if(strlen(name)>=x)name=compact[i];
#ifdef ST_ACHIEVEMENT_REVIEW
        if(i==ST_EQUIP_GADGET && g->frontier.charter){
            if(count>1u)name="Rare gear";
            else if(st_game_has_gadget(g,F_SURVEY))name="Survey";
            else if(st_game_has_gadget(g,F_CRADLE))name="Cradle -2";
            else if(st_game_has_gadget(g,F_RIG))name="Salvage rig";
        }
#endif
        if(i==ST_EQUIP_WEAPON && x==12u)name="Morgan";
        st_text_append(row,0u,name);memcpy(row+x,choice,n);
        set_bkg_tiles(0u,y,20u,1u,row);
        fill_bkg_rect_attributes(x,y++,n,1u,keep&bit?ST_UI_GOOD:ST_UI_CAUTION);
        VBK_REG=VBK_TILES;
    }
    /* The confirmation no longer needs the showroom's hull counter.
     * Keep the choice hint there so trade consequences have a whole row. */
    fill_bkg_rect(15u,0u,5u,1u,0u);
    if(available){gotoxy(16u,0u);printf("L/R");}
    {
        uint8_t row[20]={0};
        st_text_append(row,0u,st_game_hold(g)?"Cargo/rest gear sold":"Other gear sold");
        set_bkg_tiles(0u,16u,20u,1u,row);
        st_ui_color_row(16u,ST_UI_CAUTION);
    }
}

void st_draw_ship_offer(const STGame *g,uint8_t hull,uint8_t page,uint8_t keep,uint8_t mode) ST_GAME_BANKED {
    const STShipType *s=&st_shiptypes[hull];
    uint8_t confirm=page==ST_OFFER_CONFIRM,owned=st_game_ship_transfer_mask(g,g->ship_type);
    uint8_t available=st_game_ship_transfer_mask(g,hull);
    uint8_t pests=hull!=g->ship_type && st_tribbles(g);
    uint8_t status;
    int32_t delta;
    const char *warning=0,*blocked=0;
    if(!confirm)keep=available;
    status=st_game_ship_offer(g,hull,keep,&delta);
    st_showcase_frame(hull,page,pests,mode);
    if(hull==g->ship_type)blocked="CURRENT SHIP";
    else if(g->galaxy.systems[g->current].market.tech<s->min_tech)blocked="NOT SOLD HERE";
    else if(st_reactor_active(g))blocked="REACTOR ABOARD";
    else if(st_crew_occupied_berths(g)>st_crew_capacity(hull))blocked="TOO FEW CREW BERTHS";
    else if(status==ST_TRADE_DEBT)warning="REPAY DEBT FIRST";
    else if(status==ST_TRADE_NO_FUNDS)warning=g->credits>=(uint32_t)delta?"FEES RESERVED":"NOT ENOUGH CREDITS";
    else if(!confirm && !st_game_ship_gear_fits(g,hull))warning="Some gear sold";

    if(!confirm){
        specs(g,s,hull,page==ST_OFFER_DETAILS);
        gotoxy(0u,16u);printf(page?"Select: Showroom":"Up/Dn  SEL: Compare");
        st_ui_color_row(16u,ST_UI_INFO);
    }else if(owned)transfers(g,hull,owned,available,keep);
    else{
        gotoxy(1u,10u);printf("From");
        gotoxy(19u-(uint8_t)strlen(st_shiptypes[g->ship_type].name),10u);
        printf("%s",st_shiptypes[g->ship_type].name);
        st_ui_color_row(10u,ST_UI_INFO);
        gotoxy(1u,11u);printf(st_game_hold(g)?"Cargo & gear sold":"Fitted gear sold");
        st_ui_color_row(11u,ST_UI_CAUTION);
        if(!blocked){
            ledger(12u,"Cash:",g->credits,0u);
            if(status==ST_TRADE_OK)ledger(14u,"After:",g->credits-delta,ST_UI_GOOD);
            else if(delta>0 && g->credits<(uint32_t)delta)
                ledger(14u,"Short:",(uint32_t)delta-g->credits,ST_UI_CAUTION);
        }
        gotoxy(1u,16u);printf(status==ST_TRADE_OK?"Complete trade?":"Trade unavailable");
        st_ui_color_row(16u,ST_UI_INFO);
    }
    if(blocked){
        gotoxy(0,13);printf("%s",blocked);
        st_ui_color_row(13u,hull==g->ship_type?ST_UI_GOOD:ST_UI_CAUTION);
    }else if(delta<0)ledger(13u,"Refund:",(uint32_t)-delta,ST_UI_GOOD);
    else ledger(13u,"Cost:",(uint32_t)delta,ST_UI_HEADING);
    if(!confirm || owned || blocked)ledger(14u,"Cash:",g->credits,0u);
    if(page==ST_OFFER_DETAILS){
        gotoxy(0,15);printf("Vs %s",st_shiptypes[g->ship_type].name);
        gotoxy(15,15);printf("At T%u",(unsigned)g->galaxy.systems[g->current].market.tech);
        st_ui_color_row(15u,ST_UI_INFO);
    }else if(warning){
        gotoxy(0,15);printf("%s",warning);st_ui_color_row(15u,ST_UI_CAUTION);
    }else if(confirm && owned && status==ST_TRADE_OK){
        ledger(15u,"After:",g->credits-delta,ST_UI_GOOD);
    }
    st_ui_action_footer(confirm?(status==ST_TRADE_OK?ST_CTL_CONFIRM:ST_CTL_NONE):
        hull==g->ship_type?ST_CTL_NONE:ST_CTL_TRADE,confirm?ST_CTL_CANCEL:ST_CTL_BACK,0x80u);
}
