/* Read-only shipyard comparisons. GPL-2.0-or-later. */
#pragma bank 39
#include <gb/gb.h>
#include <gb/cgb.h>
#include <string.h>
#include "yard_preview.h"
#include "shipyard_ui.h"
#include "crew.h"
#include "cinematic.h"
#include "ui_colors.h"
#include "ui_text_row.h"

/* Two pips per tile, immediately after the showroom gantry. Each pair
 * can straddle at most one retained/changed boundary. Only changed
 * segments use ink 2. Growth is solid, loss is hatched even in stills. */
#define METER 102u
static const uint8_t meter_tiles[][16]={
    {0,0,0,0,0,0,0,0,68,0,0,0,0,0,0,0}, /* empty, empty */
    {0,0,0,0,224,0,224,0,228,0,224,0,0,0,0,0}, /* kept, empty */
    {0,0,0,0,238,0,238,0,238,0,238,0,0,0,0,0}, /* kept, kept */
    {0,0,0,224,0,224,0,224,4,224,0,224,0,224,0,0}, /* gain, empty */
    {0,0,0,14,224,14,224,14,224,14,224,14,0,14,0,0}, /* kept, gain */
    {0,0,0,238,0,238,0,238,0,238,0,238,0,238,0,0}, /* gain, gain */
    {0,0,0,224,0,160,0,64,4,160,0,64,0,224,0,0}, /* loss, empty */
    {0,0,0,14,224,10,224,4,224,10,224,4,0,14,0,0}, /* kept, loss */
    {0,0,0,238,0,170,0,68,0,170,0,68,0,238,0,0}, /* loss, loss */
};
void st_yard_load_meter(void) ST_GAME_BANKED {
    set_bkg_data(METER,9u,meter_tiles[0]);
}
static void accent(uint8_t x,uint8_t y,uint8_t w,uint8_t role){
    fill_bkg_rect_attributes(x,y,w,1u,role);
    VBK_REG=VBK_TILES;
}
static uint8_t direction(uint16_t now,uint16_t next){
    return next>now?ST_UI_GOOD:next<now?ST_UI_CAUTION:0u;
}
static void meter(uint8_t y,const char *label,uint16_t now,uint16_t next,uint8_t step){
    uint8_t row[20]={0},digits[9],i,n,role=direction(now,next);
    uint8_t change=next>now?3u:6u;
    uint16_t hi=next>now?next:now,lo=next>now?now:next;
    /* Fixed scale while scrolling through hulls. Scale a single gear
     * comparison to its larger value. Keep small differences visible. */
    uint8_t end=step?(uint8_t)((hi+step-1u)/step):hi?12u:0u;
    uint8_t kept=step?(uint8_t)((lo+step-1u)/step):hi?(uint8_t)(lo*12u/hi):0u;
    if(end>12u)end=12u;
    if(kept>=end)kept=role?end-1u:end;
    if(!kept && lo && end>1u)kept=1u;
    st_text_append(row,0u,label);
    for(i=0u;i<12u;i+=2u){
        uint8_t tile=0u;
        if(i+1u<kept)tile=2u;
        else if(i<kept)tile=i+1u<end?change+1u:1u;
        else if(i<end)tile=i+1u<end?change+2u:change;
        row[6u+i/2u]=METER+tile;
    }
    n=st_text_u16(digits,0u,now);
    digits[n++]=(role?'>':'=')-' ';
    i=n;
    n=st_text_u16(digits,n,next);
    /* Even 1050>700 (three Lightning shields) fits in eight cells. */
    memcpy(row+20u-n,digits,n);
    set_bkg_tiles(0u,y,20u,1u,row);
    if(y!=15u)accent(6u,y,6u,role?role:ST_UI_GOOD);
    if(role)accent(20u-n+i,y,n-i,role);
}
static void slots(uint8_t *row,uint8_t x,uint8_t y,uint8_t now,uint8_t next){
    row[x]=now+'0'-' ';
    row[x+1u]=(now==next?'=':'>')-' ';
    row[x+2u]=next+'0'-' ';
    accent(x+2u,y,1u,direction(now,next));
}
static void details(const STGame *g,uint8_t hull){
    const STShipType *a=&st_shiptypes[g->ship_type],*b=&st_shiptypes[hull];
    uint8_t row[20]={0},n;
    st_text_append(row,0u,"Laser     Shield");
    slots(row,6u,10u,a->weapon_slots,b->weapon_slots);
    slots(row,17u,10u,a->shield_slots,b->shield_slots);
    set_bkg_tiles(0u,10u,20u,1u,row);
    memset(row,0,sizeof(row));
    st_text_append(row,0u,"Gear      Crew");
    slots(row,6u,11u,a->gadget_slots,b->gadget_slots);
    slots(row,17u,11u,st_crew_capacity(g->ship_type),st_crew_capacity(hull));
    set_bkg_tiles(0u,11u,20u,1u,row);
    memset(row,0,sizeof(row));
    n=st_text_u16(row,0u,b->fuel_cost);
    st_text_append(row,n," cr/fuel");
    st_text_append(row,13u,"Need T");
    row[19]=b->min_tech+'0'-' ';
    set_bkg_tiles(0u,12u,20u,1u,row);
}
void st_yard_ship_panel(const STGame *g,uint8_t hull,uint8_t keep,uint8_t page,uint8_t mode) ST_GAME_BANKED {
    int8_t gadgets[ST_SLOTS];
    uint16_t hull_max;
    if(mode==ST_SHOWCASE_ENTER)st_yard_load_meter();
    if(page==ST_OFFER_DETAILS){st_yard_highlight(0u);details(g,hull);return;}
    st_ship_planned_gadgets(g,hull,keep,gadgets);
    set_bkg_palette_entry(ST_UI_GOOD,1u,RGB(11,24,29));
    set_bkg_palette_entry(ST_UI_CAUTION,1u,RGB(11,24,29));
    st_yard_highlight(ST_YARD_SHIP);
    meter(10u,"Cargo",st_game_cargo_bays(g),st_loadout_bays(g,hull,gadgets),5u);
    meter(11u,"Fuel",st_game_fuel_tanks(g),st_loadout_fuel(hull,gadgets),2u);
    hull_max=st_game_hull_max(g);
    meter(12u,"Hull",hull_max,hull==g->ship_type?hull_max:st_shiptypes[hull].hull_strength,20u);
}
void st_yard_kept_capacity(const STGame *g,uint8_t hull,uint8_t keep) ST_GAME_BANKED {
    int8_t gadgets[ST_SLOTS];
    uint8_t row[8]={0},n;
    st_ship_planned_gadgets(g,hull,keep,gadgets);
    n=st_text_u16(row,st_text_append(row,0u,"C"),st_loadout_bays(g,hull,gadgets));
    st_text_u16(row,st_text_append(row,n," F"),st_loadout_fuel(hull,gadgets));
    set_bkg_tiles(12u,1u,8u,1u,row);
}
static void gear_meter(const char *label,uint16_t now,uint16_t next){
    set_bkg_palette_entry(0u,1u,RGB(10,21,27));
    st_yard_highlight(next>now?ST_YARD_GAIN:next<now?ST_YARD_LOSS:0u);
    meter(15u,label,now,next,0u);
}
void st_yard_gear_panel(const STGame *g,uint8_t cat,uint8_t item,uint8_t slot,uint8_t status) ST_GAME_BANKED {
    int8_t gadgets[ST_SLOTS];
    uint8_t i,skill,sell=slot<ST_SLOTS;
    uint16_t now=0u,power;
    st_yard_highlight(0u);
    if(status!=ST_TRADE_OK)return;
    if(cat!=ST_EQUIP_GADGET){
        if(cat==ST_EQUIP_SHIELD){
            now=st_game_shield_total(g,1u);
            power=st_shields[item].power;
        }else{
            for(i=0u;i<ST_SLOTS;i++)if(g->weapon[i]>=0)now+=st_weapons[(uint8_t)g->weapon[i]].power;
            power=st_weapons[item].power;
        }
        gear_meter(cat==ST_EQUIP_SHIELD?"Shield":"Power",now,sell?now-power:now+power);
        return;
    }
    memcpy(gadgets,g->gadget,ST_SLOTS);
    if(sell)gadgets[slot]=-1;
    else for(i=0u;i<ST_SLOTS;i++)if(gadgets[i]<0){gadgets[i]=item;break;}
    if(item==ST_GADGET_FUEL_COMPACTOR)
        gear_meter("Fuel",st_game_fuel_tanks(g),st_loadout_fuel(g->ship_type,gadgets));
    else if(item==ST_GADGET_AUTO_REPAIR || item==ST_GADGET_TARGETING ||
            item==ST_GADGET_NAVIGATING || item==ST_GADGET_CLOAKING){
        skill=item==ST_GADGET_AUTO_REPAIR?ST_SKILL_ENGINEER:item==ST_GADGET_TARGETING?ST_SKILL_FIGHTER:ST_SKILL_PILOT;
        gear_meter(skill==ST_SKILL_ENGINEER?"Repair":skill==ST_SKILL_FIGHTER?"Fight":"Pilot",
            st_game_effective_skill(g,skill),st_loadout_skill(g,skill,gadgets));
    }
#ifdef ST_ACHIEVEMENT_REVIEW
    else if(item==F_SURVEY || item==F_RIG){
        for(i=0u;i<st_shiptypes[g->ship_type].gadget_slots;i++)if(g->gadget[i]<0)++now;
        gear_meter("Free",now,sell?now+1u:now-1u);
    }
#endif
    else gear_meter("Cargo",st_game_cargo_bays(g),st_loadout_bays(g,g->ship_type,gadgets));
}
