#ifdef __SDCC
#pragma bank 6
#endif
/* Original Shiptype and equipment rules adapted from:
 * Space Trader 1.2.2 Src/ShipPrice.c, Src/BuyShipEvent.c, Src/Cargo.c,
 * Src/Shipyard.c. (C) Pieter Spronck 2000-2005; GPL-2.0-or-later.
 * Ship purchases settle cargo and ordinary equipment in the trade-in.
 */
#include "lifetime.h"
#include "game.h"
#ifdef ST_CHALLENGE_LAB
#include "challenge_lab.h"
#define ST_SERVICE_PRICE(n) st_lab_cost(n)
#else
#define ST_SERVICE_PRICE(n) (n)
#endif
#include "crew.h"
#include "bank_rules.h"
#include "campaign.h"
#include "cargo_quests.h"
#include "boss_quests.h"
#include <string.h>

static uint8_t slot_capacity(uint8_t ship_type, uint8_t category){
    const STShipType *ship=&st_shiptypes[ship_type];
    if(category==ST_EQUIP_WEAPON)return ship->weapon_slots;
    if(category==ST_EQUIP_SHIELD)return ship->shield_slots;
    if(category==ST_EQUIP_GADGET)return ship->gadget_slots;
    return 0;
}
static int8_t *slot_array(STGame *g,uint8_t category){
    if(category==ST_EQUIP_WEAPON)return g->weapon;
    if(category==ST_EQUIP_SHIELD)return g->shield;
    if(category==ST_EQUIP_GADGET)return g->gadget;
    return 0;
}
static uint32_t gear_price(uint8_t category,uint8_t item){
    if(category==ST_EQUIP_WEAPON && item<ST_WEAPONS)return st_weapons[item].price;
    if(category==ST_EQUIP_SHIELD && item<ST_SHIELDS)return st_shields[item].price;
    if(category==ST_EQUIP_GADGET && item<ST_GADGETS)return st_gadgets[item].price;
    return 0;
}
static uint8_t gear_tech(uint8_t category,uint8_t item){
    if(category==ST_EQUIP_WEAPON && item<ST_WEAPONS)return st_weapons[item].min_tech;
    if(category==ST_EQUIP_SHIELD && item<ST_SHIELDS)return st_shields[item].min_tech;
    if(category==ST_EQUIP_GADGET && item<ST_GADGETS)return st_gadgets[item].min_tech;
    return 255;
}
uint8_t st_game_cargo_bays(const STGame *g) ST_GAME_BANKED {
    return st_loadout_bays(g,g->ship_type,g->gadget);
}
uint8_t st_loadout_bays(const STGame *g,uint8_t hull,const int8_t *gadgets) ST_GAME_BANKED {
    uint8_t i;
    uint8_t bays=st_shiptypes[hull].cargo_bays;
#ifdef ST_ACHIEVEMENT_REVIEW
    uint8_t cradle=0u;
#endif
    for(i=0;i<ST_SLOTS;i++)
        if(gadgets[i]==ST_GADGET_EXTRA_BAYS)bays+=5u;
#ifdef ST_ACHIEVEMENT_REVIEW
        else if(gadgets[i]==ST_GADGET_SMUGGLER)bays+=ST_HIDDEN_BAYS;
        else if(gadgets[i]==F_CRADLE)cradle=2u;
    bays-=cradle;
    if(g->frontier.passengers)bays=bays>=g->frontier.passengers?(uint8_t)(bays-g->frontier.passengers):0u;
#endif
    if(g->campaign.medicine==1u)
        bays=(uint8_t)(bays>=ST_EVENT_MEDICINE_BAYS ? bays-ST_EVENT_MEDICINE_BAYS : 0u);
    i=st_reactor_bays(g);
    return bays>=i ? (uint8_t)(bays-i) : 0u;
}
uint8_t st_game_has_gadget(const STGame *g,uint8_t item) ST_GAME_BANKED {
    return st_loadout_has(g->gadget,item);
}
uint8_t st_loadout_has(const int8_t *gadgets,uint8_t item) ST_GAME_BANKED {
    uint8_t i;
    if(item>=ST_GADGETS)return 0u;
    for(i=0;i<ST_SLOTS;i++)
        if(gadgets[i]==(int8_t)item)return 1u;
    return 0u;
}
uint8_t st_game_fuel_tanks(const STGame *g) ST_GAME_BANKED {
    return st_loadout_fuel(g->ship_type,g->gadget);
}
uint8_t st_loadout_fuel(uint8_t hull,const int8_t *gadgets) ST_GAME_BANKED {
    return st_loadout_has(gadgets,ST_GADGET_FUEL_COMPACTOR)?18u:st_shiptypes[hull].fuel_tanks;
}
uint8_t st_game_fuel_cost(const STGame *g) ST_GAME_BANKED {
    return ST_SERVICE_PRICE(st_shiptypes[g->ship_type].fuel_cost);
}
uint16_t st_game_hull_max(const STGame *g) ST_GAME_BANKED {
    return (uint16_t)(st_shiptypes[g->ship_type].hull_strength+
        (g->scarab_status==ST_SCARAB_UPGRADED ? ST_SCARAB_HULL_BONUS : 0u));
}
uint8_t st_game_repair(STGame *g,uint16_t points) ST_GAME_BANKED {
    uint16_t missing,max_hull,price;
    if(!points)return ST_TRADE_NONE;
    max_hull=st_game_hull_max(g);
    if(g->hull>=max_hull)return ST_TRADE_NONE;
    price=ST_SERVICE_PRICE(st_shiptypes[g->ship_type].repair_cost);
    missing=(uint16_t)(max_hull-g->hull);
    if(points>missing)points=missing;
    if(price){
        if(points>g->credits/price)points=(uint16_t)(g->credits/price);
        if(!points)return ST_TRADE_NO_FUNDS;
    }
    g->hull+=points;
    g->credits-=(uint32_t)points*price;
    return ST_TRADE_OK;
}
int32_t st_game_ship_without_cargo(const STGame *g,uint8_t insured) ST_GAME_BANKED {
    uint8_t i;
    const STShipType *ship=&st_shiptypes[g->ship_type];
    int32_t value=(int32_t)(ship->price*((!insured && st_tribbles(g)) ? 1UL : 3UL)/4UL);
    value-=(int32_t)(st_game_hull_max(g)-g->hull)*ship->repair_cost;
    value-=(int32_t)(st_game_fuel_tanks(g)-g->fuel)*ship->fuel_cost;
    for(i=0;i<ST_SLOTS;i++){
        if(g->weapon[i]>=0)value+=(int32_t)(st_weapons[(uint8_t)g->weapon[i]].price*3UL/4UL);
        if(g->shield[i]>=0)value+=(int32_t)(st_shields[(uint8_t)g->shield[i]].price*3UL/4UL);
        if(g->gadget[i]>=0)value+=(int32_t)(st_gadgets[(uint8_t)g->gadget[i]].price*3UL/4UL);
    }
    return value;
}
int32_t st_game_ship_tradein(const STGame *g) ST_GAME_BANKED {
    uint8_t i;
    int32_t value=st_game_ship_without_cargo(g,0u);
    for(i=0;i<ST_GOODS;i++)value+=(int32_t)g->cost_basis[i];
    return value;
}
typedef struct {
    int8_t gear[3][ST_SLOTS];
    uint16_t shield_strength[ST_SLOTS];
    int32_t value;
} STGearTransfer;

static uint8_t transferable(uint8_t category,int8_t item){
#ifdef ST_ACHIEVEMENT_REVIEW
    if(category==ST_EQUIP_GADGET && item>=F_SURVEY)return 1u;
#endif
    if(category==ST_EQUIP_GADGET)return item==ST_GADGET_FUEL_COMPACTOR;
    return item>=(int8_t)(category==ST_EQUIP_WEAPON?ST_BUYABLE_WEAPONS:ST_BUYABLE_SHIELDS);
}
static uint8_t rare_count(const STGame *g,uint8_t category){
    const int8_t *items=category==ST_EQUIP_WEAPON?g->weapon:
        category==ST_EQUIP_SHIELD?g->shield:g->gadget;
    uint8_t i,count=0u;
    for(i=0u;i<ST_SLOTS;i++)if(transferable(category,items[i]))++count;
    return count;
}
static void plan_gear_transfer(const STGame *g,uint8_t next,uint8_t keep,STGearTransfer *transfer){
    const int8_t *const current[]={g->weapon,g->shield,g->gadget};
    uint8_t category,i;
    memset(transfer->gear,-1,sizeof(transfer->gear));
    memset(transfer->shield_strength,0,sizeof(transfer->shield_strength));
    transfer->value=0;
    for(category=0;category<3u;category++){
        uint8_t slot=0,capacity=slot_capacity(next,category);
        if(!(keep&(1u<<category)))continue;
        for(i=0;i<ST_SLOTS;i++){
            int8_t item=current[category][i];
            if(!transferable(category,item))continue;
            /* Keep the copies that fit, in existing slot order. The
             * remaining copies stay included in the ship's trade-in. */
            if(slot>=capacity)break;
            transfer->gear[category][slot]=item;
            /* Retention cancels the corresponding trade-in credit. Palm's
             * lower transfer fees allowed profitable repeated hull swaps. */
            transfer->value+=(int32_t)(gear_price(category,(uint8_t)item)*3UL/4UL);
            if(category==ST_EQUIP_SHIELD)transfer->shield_strength[slot]=g->shield_strength[i];
            ++slot;
        }
    }
}

void st_ship_planned_gadgets(const STGame *g,uint8_t next,uint8_t keep,int8_t *out) ST_GAME_BANKED {
    STGearTransfer plan;
    if(next==g->ship_type || next>=ST_BUYABLE_SHIPS){
        memcpy(out,g->gadget,ST_SLOTS);
        return;
    }
    plan_gear_transfer(g,next,keep & (1u<<ST_EQUIP_GADGET),&plan);
    memcpy(out,plan.gear[ST_EQUIP_GADGET],ST_SLOTS);
}

uint8_t st_game_ship_transfer_count(const STGame *g,uint8_t ship_type,uint8_t category) ST_GAME_BANKED {
    uint8_t count,capacity;
    if(ship_type>=ST_BUYABLE_SHIPS || category>ST_EQUIP_GADGET)return 0u;
    count=rare_count(g,category);
    capacity=slot_capacity(ship_type,category);
    return count<capacity?count:capacity;
}
uint8_t st_game_ship_transfer_mask(const STGame *g,uint8_t ship_type) ST_GAME_BANKED {
    uint8_t category,mask=0u;
    if(ship_type>=ST_BUYABLE_SHIPS)return 0u;
    for(category=0u;category<3u;category++){
        if(slot_capacity(ship_type,category) && rare_count(g,category))mask|=(uint8_t)(1u<<category);
    }
    return mask;
}
uint8_t st_game_ship_gear_fits(const STGame *g,uint8_t ship_type) ST_GAME_BANKED {
    uint8_t category;
    if(ship_type>=ST_BUYABLE_SHIPS)return 0u;
    for(category=0u;category<3u;category++)
        if(rare_count(g,category)>slot_capacity(ship_type,category))return 0u;
    return 1u;
}

/* The next premium covers what leaves the yard. A replacement hull is
 * fully repaired and fuelled. Adding equipment keeps current damage and
 * fuel deductions. Neither case requires speculatively changing the ship. */
static uint8_t can_pay(const STGame *g,uint32_t price,uint8_t hull,int32_t gear_value){
    STBank bank={0};
    int32_t value=0;
    if(!(g->preferences&ST_PREF_RESERVE))return price<=g->credits;
    bank.credits=g->credits;
    bank.insurance=g->services.insurance;
    bank.no_claim=g->services.no_claim;
    if(bank.insurance){
        value=hull==g->ship_type ? st_game_ship_without_cargo(g,1u) :
            (int32_t)(st_shiptypes[hull].price*3UL/4UL);
        value+=gear_value;
    }
    return price<=st_bank_to_spend(&bank,1u,st_crew_wages(g),value);
}

static uint8_t ship_offer(const STGame *g,uint8_t next,uint8_t keep,int32_t *delta,STGearTransfer *transfer){
    int32_t cost;
    *delta=0;
    if(next>=ST_BUYABLE_SHIPS || next==g->ship_type || st_reactor_active(g))return ST_TRADE_UNAVAILABLE;
    if(st_shiptypes[next].min_tech>g->galaxy.systems[g->current].market.tech)
        return ST_TRADE_UNAVAILABLE;
    if(st_crew_occupied_berths(g)>st_crew_capacity(next))return ST_TRADE_NO_SLOT;
    if(keep&~st_game_ship_transfer_mask(g,next))return ST_TRADE_NO_SLOT;
    plan_gear_transfer(g,next,keep,transfer);
    cost=(int32_t)(st_shiptypes[next].price*(uint32_t)(100u-g->trader_skill)/100u)-st_game_ship_tradein(g);
    /* The original one-credit minimum applies to the base quote. Cap a
     * refund only after subtracting the gear the player elected to keep. */
    cost=(cost ? cost : 1L)+transfer->value;
    if(cost<0 && (uint32_t)(-cost)>ST_MAX_CREDITS-g->credits)
        cost=-(int32_t)(ST_MAX_CREDITS-g->credits);
    *delta=cost;
    if(cost<=0)return ST_TRADE_OK;
    if(g->debt)return ST_TRADE_DEBT;
    return can_pay(g,(uint32_t)cost,next,transfer->value)?ST_TRADE_OK:ST_TRADE_NO_FUNDS;
}
uint8_t st_game_ship_offer(const STGame *g,uint8_t next,uint8_t keep,int32_t *delta) ST_GAME_BANKED {
    STGearTransfer transfer;
    return ship_offer(g,next,keep,delta,&transfer);
}
int32_t st_game_ship_delta_selected(const STGame *g,uint8_t ship_type,uint8_t keep) ST_GAME_BANKED {
    int32_t delta;
    st_game_ship_offer(g,ship_type,keep,&delta);
    return delta;
}
int32_t st_game_ship_delta(const STGame *g,uint8_t ship_type) ST_GAME_BANKED {
    return st_game_ship_delta_selected(g,ship_type,st_game_ship_transfer_mask(g,ship_type));
}
uint8_t st_game_purchase_ship_selected(STGame *g,uint8_t next,uint8_t keep) ST_GAME_BANKED {
    int32_t delta;
    STGearTransfer transfer;
    uint8_t status=ship_offer(g,next,keep,&delta,&transfer);
    if(status!=ST_TRADE_OK)return status;
    if(delta>0)g->credits-=(uint32_t)delta;
    else g->credits+=(uint32_t)(-delta);
    st_tribbles_set(g,0u);
    st_scarab_ship_replaced(g);
    st_lifetime_increment(g,ST_SHIPS_BOUGHT);
    g->ship_type=next;
    g->hull=st_shiptypes[next].hull_strength;
    memset(g->cargo,0,sizeof(g->cargo));
    memset(g->cost_basis,0,sizeof(g->cost_basis));
    memcpy(g->weapon,transfer.gear[ST_EQUIP_WEAPON],sizeof(g->weapon));
    memcpy(g->shield,transfer.gear[ST_EQUIP_SHIELD],sizeof(g->shield));
    memcpy(g->gadget,transfer.gear[ST_EQUIP_GADGET],sizeof(g->gadget));
    memcpy(g->shield_strength,transfer.shield_strength,sizeof(g->shield_strength));
    g->fuel=st_game_fuel_tanks(g);
    return ST_TRADE_OK;
}
/* One authoritative eligibility path for preview and commit. */
static uint8_t equipment_offer(const STGame *g,uint8_t cat,uint8_t item,
                               uint8_t *slot,uint32_t *cost){
    uint8_t i,limit;
    uint32_t price,list;
    const int8_t *slots;
    if((cat==ST_EQUIP_WEAPON && item>=ST_BUYABLE_WEAPONS) ||
       (cat==ST_EQUIP_SHIELD && item>=ST_BUYABLE_SHIELDS) ||
       (cat==ST_EQUIP_GADGET && item>=ST_BUYABLE_GADGETS
#ifdef ST_ACHIEVEMENT_REVIEW
        && !(item==ST_GADGET_SMUGGLER && g->career_extension[ST_NG_CAREER_BYTE] &&
             g->galaxy.systems[g->current].market.politics==0u) /* Anarchy */
#endif
       ) ||
       cat>ST_EQUIP_GADGET)return ST_TRADE_UNAVAILABLE;
    if(cat==ST_EQUIP_GADGET && item!=ST_GADGET_EXTRA_BAYS && st_game_has_gadget(g,item))
        return ST_TRADE_UNAVAILABLE;
    if(gear_tech(cat,item)>g->galaxy.systems[g->current].market.tech)
        return ST_TRADE_UNAVAILABLE;
    slots=cat==ST_EQUIP_WEAPON?g->weapon:cat==ST_EQUIP_SHIELD?g->shield:g->gadget;
    limit=slot_capacity(g->ship_type,cat);
    for(i=0;i<limit;i++)if(slots[i]<0)break;
    if(i>=limit)return ST_TRADE_NO_SLOT;
    if(g->debt)return ST_TRADE_DEBT;
    list=gear_price(cat,item);
    price=list*(uint32_t)(100u-g->trader_skill)/100u;
    if(!can_pay(g,price,g->ship_type,(int32_t)(list*3UL/4UL)))return ST_TRADE_NO_FUNDS;
    *slot=i;*cost=price;
    return ST_TRADE_OK;
}
uint8_t st_game_equipment_buy_status(const STGame *g,uint8_t cat,uint8_t item) ST_GAME_BANKED {
    uint8_t slot;
    uint32_t price;
    return equipment_offer(g,cat,item,&slot,&price);
}
uint8_t st_game_purchase_ship(STGame *g,uint8_t next) ST_GAME_BANKED {
    return st_game_purchase_ship_selected(g,next,st_game_ship_transfer_mask(g,next));
}
uint8_t st_game_buy_equipment(STGame *g,uint8_t cat,uint8_t item) ST_GAME_BANKED {
    uint8_t i,status;
    uint32_t price;
    status=equipment_offer(g,cat,item,&i,&price);
    if(status!=ST_TRADE_OK)return status;
    g->credits-=price;
    slot_array(g,cat)[i]=(int8_t)item;
    if(cat==ST_EQUIP_SHIELD)g->shield_strength[i]=st_shields[item].power;
    return ST_TRADE_OK;
}
uint8_t st_game_equipment_sell_quote(const STGame *g,uint8_t cat,uint8_t slot,uint32_t *refund) ST_GAME_BANKED {
    uint8_t limit;
    const int8_t *items;
    *refund=0UL;
    if(cat>ST_EQUIP_GADGET || slot>=ST_SLOTS)return ST_TRADE_UNAVAILABLE;
    items=cat==ST_EQUIP_WEAPON?g->weapon:cat==ST_EQUIP_SHIELD?g->shield:g->gadget;
    limit=slot_capacity(g->ship_type,cat);
    if(slot>=limit || items[slot]<0)return ST_TRADE_UNAVAILABLE;
    if(cat==ST_EQUIP_GADGET){
        uint8_t lost=items[slot]==ST_GADGET_EXTRA_BAYS?5u:0u;
#ifdef ST_ACHIEVEMENT_REVIEW
        if(items[slot]==ST_GADGET_SMUGGLER)lost=ST_HIDDEN_BAYS;
#endif
        if(lost && st_game_hold(g)+lost>st_game_cargo_bays(g))return ST_TRADE_NO_SPACE;
    }
    *refund=gear_price(cat,(uint8_t)items[slot])*3UL/4UL;
    if(*refund>ST_MAX_CREDITS-g->credits)*refund=ST_MAX_CREDITS-g->credits;
    return ST_TRADE_OK;
}
uint8_t st_game_sell_equipment(STGame *g,uint8_t cat,uint8_t slot) ST_GAME_BANKED {
    uint8_t i,limit,status;
    int8_t *items;
    uint32_t price;
    status=st_game_equipment_sell_quote(g,cat,slot,&price);
    if(status!=ST_TRADE_OK)return status;
    items=slot_array(g,cat);
    limit=slot_capacity(g->ship_type,cat);
    g->credits+=price;
    for(i=slot;i+1u<limit;i++){
        items[i]=items[i+1u];
        if(cat==ST_EQUIP_SHIELD)g->shield_strength[i]=g->shield_strength[i+1u];
    }
    items[limit-1u]=-1;
    if(cat==ST_EQUIP_SHIELD)g->shield_strength[limit-1u]=0;
    if(cat==ST_EQUIP_GADGET){
        uint8_t capacity=st_game_fuel_tanks(g);
        if(g->fuel>capacity)g->fuel=capacity;
    }
    return ST_TRADE_OK;
}
