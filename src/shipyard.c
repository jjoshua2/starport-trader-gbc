#ifdef __SDCC
#pragma bank 6
#endif
/* Original Shiptype and equipment rules adapted from:
 * Space Trader 1.2.2 Src/ShipPrice.c, Src/BuyShipEvent.c, Src/Cargo.c,
 * Src/Shipyard.c. (C) Pieter Spronck 2000-2005; GPL-2.0-or-later.
 * Alpha limitations: full crew, passenger, debt, rare-gear transfer and
 * special story restrictions not yet modeled; purchase is atomic.
 */
#include "game.h"
#include <string.h>

static uint8_t slot_capacity(const STGame *g, uint8_t category){
    const STShipType *ship=&st_shiptypes[g->ship_type];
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
    uint8_t i;
    uint8_t bays=st_shiptypes[g->ship_type].cargo_bays;
    for(i=0;i<ST_SLOTS;i++)
        if(g->gadget[i]==ST_GADGET_EXTRA_BAYS)bays+=5u;
    return bays;
}
uint8_t st_game_fuel_tanks(const STGame *g) ST_GAME_BANKED {
    uint8_t i;
    for(i=0;i<ST_SLOTS;i++)
        if(g->gadget[i]==ST_GADGET_FUEL_COMPACTOR)return 18u;
    return st_shiptypes[g->ship_type].fuel_tanks;
}
uint8_t st_game_fuel_cost(const STGame *g) ST_GAME_BANKED {
    return st_shiptypes[g->ship_type].fuel_cost;
}
uint8_t st_game_repair(STGame *g,uint16_t points) ST_GAME_BANKED {
    uint16_t missing,max_hull,price;
    if(!points)return ST_TRADE_NONE;
    max_hull=st_shiptypes[g->ship_type].hull_strength;
    if(g->hull>=max_hull)return ST_TRADE_NONE;
    price=st_shiptypes[g->ship_type].repair_cost;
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
int32_t st_game_ship_tradein(const STGame *g) ST_GAME_BANKED {
    uint8_t i;
    const STShipType *ship=&st_shiptypes[g->ship_type];
    int32_t value=(int32_t)(ship->price*3UL/4UL);
    value-=(int32_t)(ship->hull_strength-g->hull)*ship->repair_cost;
    value-=(int32_t)(ship->fuel_tanks-g->fuel)*ship->fuel_cost;
    for(i=0;i<ST_SLOTS;i++){
        if(g->weapon[i]>=0)value+=(int32_t)(st_weapons[(uint8_t)g->weapon[i]].price*3UL/4UL);
        if(g->shield[i]>=0)value+=(int32_t)(st_shields[(uint8_t)g->shield[i]].price*3UL/4UL);
        if(g->gadget[i]>=0)value+=(int32_t)(st_gadgets[(uint8_t)g->gadget[i]].price*3UL/4UL);
    }
    for(i=0;i<ST_GOODS;i++)value+=(int32_t)g->cost_basis[i];
    return value;
}
int32_t st_game_ship_delta(const STGame *g,uint8_t ship_type) ST_GAME_BANKED {
    uint32_t base;
    if(ship_type>=ST_BUYABLE_SHIPS || ship_type==g->ship_type)return 0;
    if(st_shiptypes[ship_type].min_tech>g->galaxy.systems[g->current].market.tech)return 0;
    base=(st_shiptypes[ship_type].price*(uint32_t)(100u-g->trader_skill))/100u;
    return (int32_t)base-st_game_ship_tradein(g);
}
uint8_t st_game_purchase_ship(STGame *g,uint8_t next) ST_GAME_BANKED {
    int32_t delta;
    uint8_t i;
    if(next>=ST_BUYABLE_SHIPS || next==g->ship_type)return ST_TRADE_UNAVAILABLE;
    if(st_shiptypes[next].min_tech>g->galaxy.systems[g->current].market.tech)
        return ST_TRADE_UNAVAILABLE;
    delta=st_game_ship_delta(g,next);
    if(delta>0 && g->credits<(uint32_t)delta)return ST_TRADE_NO_FUNDS;
    if(delta>0)g->credits-=(uint32_t)delta;
    else {
        g->credits+=(uint32_t)(-delta);
        if(g->credits>ST_MAX_CREDITS)g->credits=ST_MAX_CREDITS;
    }
    /* Original CreateShip resets cargo, equipment and fills fuel/hull. */
    g->ship_type=next;
    g->hull=st_shiptypes[next].hull_strength;
    for(i=0;i<ST_GOODS;i++){
        g->cargo[i]=0;
        g->cost_basis[i]=0;
    }
    for(i=0;i<ST_SLOTS;i++){
        g->weapon[i]=-1;g->shield[i]=-1;g->gadget[i]=-1;
        g->shield_strength[i]=0;
    }
    g->fuel=st_game_fuel_tanks(g);
    return ST_TRADE_OK;
}
uint8_t st_game_buy_equipment(STGame *g,uint8_t cat,uint8_t item) ST_GAME_BANKED {
    uint8_t i,limit;
    uint32_t price;
    int8_t *slots;
    if((cat==ST_EQUIP_WEAPON && item>=ST_BUYABLE_WEAPONS) ||
       (cat==ST_EQUIP_SHIELD && item>=ST_BUYABLE_SHIELDS) ||
       (cat==ST_EQUIP_GADGET && item>=ST_BUYABLE_GADGETS) ||
       cat>ST_EQUIP_GADGET)return ST_TRADE_UNAVAILABLE;
    if(gear_tech(cat,item)>g->galaxy.systems[g->current].market.tech)
        return ST_TRADE_UNAVAILABLE;
    slots=slot_array(g,cat);
    limit=slot_capacity(g,cat);
    for(i=0;i<limit;i++)if(slots[i]<0)break;
    if(i>=limit)return ST_TRADE_NO_SLOT;
    price=gear_price(cat,item)*(uint32_t)(100u-g->trader_skill)/100u;
    if(g->credits<price)return ST_TRADE_NO_FUNDS;
    g->credits-=price;
    slots[i]=(int8_t)item;
    if(cat==ST_EQUIP_SHIELD)g->shield_strength[i]=st_shields[item].power;
    return ST_TRADE_OK;
}
uint8_t st_game_sell_equipment(STGame *g,uint8_t cat,uint8_t slot) ST_GAME_BANKED {
    uint8_t i,limit;
    int8_t *items;
    uint32_t price;
    if(cat>ST_EQUIP_GADGET || slot>=ST_SLOTS)return ST_TRADE_UNAVAILABLE;
    items=slot_array(g,cat);
    limit=slot_capacity(g,cat);
    if(slot>=limit || items[slot]<0)return ST_TRADE_UNAVAILABLE;
    if(cat==ST_EQUIP_GADGET && items[slot]==ST_GADGET_EXTRA_BAYS &&
       st_game_hold(g)>(uint16_t)(st_game_cargo_bays(g)-5u))
       return ST_TRADE_NO_SPACE;
    price=gear_price(cat,(uint8_t)items[slot])*3UL/4UL;
    g->credits+=price;
    if(g->credits>ST_MAX_CREDITS)g->credits=ST_MAX_CREDITS;
    for(i=slot;i+1u<limit;i++){
        items[i]=items[i+1u];
        if(cat==ST_EQUIP_SHIELD)g->shield_strength[i]=g->shield_strength[i+1u];
    }
    items[limit-1u]=-1;
    if(cat==ST_EQUIP_SHIELD)g->shield_strength[limit-1u]=0;
    return ST_TRADE_OK;
}
