/* Original Space Trader 1.2.2 ship and equipment constants.
 * Copyright (C) 2000-2005 Pieter Spronck; GPL-2.0-or-later.
 * Numeric values and 10 purchasable / 5 special ships are unchanged.
 */
#ifndef ST_SHIP_CATALOG_H
#define ST_SHIP_CATALOG_H
#include <stdint.h>
#define ST_SHIPS 15u
#define ST_BUYABLE_SHIPS 10u
#define ST_SHIP_GNAT 1u
#define ST_SHIP_GRASSHOPPER 7u
#define ST_SHIP_MANTIS 12u
#define ST_WEAPONS 4u
#define ST_BUYABLE_WEAPONS 3u
#define ST_SHIELDS 3u
#define ST_BUYABLE_SHIELDS 2u
#ifdef ST_ACHIEVEMENT_REVIEW
/* Append only. ID 5 is still the quest reward in every save. */
#define ST_GADGET_SMUGGLER 6u
#define ST_HIDDEN_BAYS 2u
#define ST_GADGETS 10u
#else
#define ST_GADGETS 6u
#endif
#define ST_BUYABLE_GADGETS 5u
#define ST_SLOTS 3u
#define ST_GADGET_EXTRA_BAYS 0u
#define ST_GADGET_AUTO_REPAIR 1u
#define ST_GADGET_NAVIGATING 2u
#define ST_GADGET_TARGETING 3u
#define ST_GADGET_CLOAKING 4u
#define ST_GADGET_FUEL_COMPACTOR 5u
#define ST_GADGET_SKILL_BONUS 3u
#define ST_GADGET_CLOAK_PILOT_BONUS 2u
typedef struct {
    const char *name;
    uint8_t cargo_bays,weapon_slots,shield_slots,gadget_slots,crew_quarters;
    uint8_t fuel_tanks,min_tech,fuel_cost;
    uint32_t price;
    int16_t bounty,occurrence;
    uint16_t hull_strength;
    int8_t police,pirates,traders;
    uint8_t repair_cost,size;
} STShipType;
typedef struct {
    const char *name;
    uint16_t power;
    uint32_t price;
    uint8_t min_tech,chance;
} STWeaponType;
typedef STWeaponType STShieldType;
typedef struct {
    const char *name;
    uint32_t price;
    uint8_t min_tech,chance;
} STGadgetType;
extern const STShipType st_shiptypes[ST_SHIPS];
extern const STWeaponType st_weapons[ST_WEAPONS];
extern const STShieldType st_shields[ST_SHIELDS];
extern const STGadgetType st_gadgets[ST_GADGETS];
#endif
