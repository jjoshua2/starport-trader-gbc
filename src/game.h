/* Controller-neutral gameplay state. Copyright 2026 Starport Trader contributors.
 * Original Space Trader rules by Pieter Spronck, GPL-2.0-or-later.
 * PREVIEW: Gnat trading/fuel/galaxy only. Quests/combat/loans not yet ported.
 */
#ifndef STARPORT_GAME_H
#define STARPORT_GAME_H
#include "galaxy.h"
#include "ship_catalog.h"
#include "campaign.h"
#ifdef __SDCC
#define ST_GAME_BANKED __banked
#else
#define ST_GAME_BANKED
#endif
#include "encounter_game.h"
#define ST_MAX_CREDITS 99999999UL
#define ST_TRADE_OK 0
#define ST_TRADE_NONE 1
#define ST_TRADE_NO_FUNDS 2
#define ST_TRADE_NO_SPACE 3
#define ST_TRAVEL_TOO_FAR 4
#define ST_TRAVEL_NO_FUEL 5
#define ST_TRAVEL_NO_FUNDS 6
#define ST_TRAVEL_INVALID 7
#define ST_TRADE_UNAVAILABLE 8
#define ST_TRADE_NO_SLOT 9
#define ST_EQUIP_WEAPON 0u
#define ST_EQUIP_SHIELD 1u
#define ST_EQUIP_GADGET 2u
typedef struct {
    uint32_t fees_paid; /* Lifetime crew wages and insurance premiums. */
    uint16_t no_claim;
    uint8_t crew_roles,escape_pod,insurance;
    uint8_t crew_specialists; /* Subset of crew_roles, identifying named hires. */
} STShipServices;

typedef struct {
    STGalaxy galaxy;
    uint16_t cargo[ST_GOODS];
    uint16_t buy_price[ST_GOODS], sell_price[ST_GOODS];
    uint32_t credits;
    uint32_t debt;
    uint32_t cost_basis[ST_GOODS];
    uint16_t days;
    uint8_t current, fuel, difficulty;
    uint8_t ship_type, trader_skill;
    uint8_t commander_pilot,commander_fighter,commander_trader,commander_engineer;
    uint16_t hull;
    int8_t weapon[ST_SLOTS], shield[ST_SLOTS], gadget[ST_SLOTS];
    uint16_t shield_strength[ST_SLOTS];
    int16_t police_score;
    STEncounterState encounter;
    uint16_t reputation;
    uint8_t game_over;
    /* Keep the v5/v6 prefix at the same ABI alignment for migration. */
    STShipServices services;
    STCampaign campaign;
    uint8_t tracked_system;
    uint8_t beacon_arrival;
} STGame;
#define ST_SKILL_PILOT 0u
#define ST_SKILL_FIGHTER 1u
#define ST_SKILL_TRADER 2u
#define ST_SKILL_ENGINEER 3u
uint8_t st_game_effective_skill(const STGame *g,uint8_t skill) ST_GAME_BANKED;
uint8_t st_game_new_commander(STGame *g,uint32_t seed,uint8_t difficulty,
                              uint8_t pilot,uint8_t fighter,uint8_t trader,uint8_t engineer) ST_GAME_BANKED;
uint8_t st_game_new(STGame *g, uint32_t seed, uint8_t difficulty) ST_GAME_BANKED;
void st_game_begin_encounter_route(STGame *g) ST_ENC_GAME_BANKED;
/* Reopen an unresolved campaign contact from its port, without a travel roll. */
uint8_t st_game_encounter_special(STGame *g,uint8_t kind) ST_ENC_GAME_BANKED;
uint8_t st_game_encounter_next(STGame *g) ST_ENC_GAME_BANKED;
uint8_t st_game_encounter_action(STGame *g,uint8_t action) ST_ENC_GAME_BANKED;
uint16_t st_game_encounter_bribe(const STGame *g) ST_ENC_GAME_BANKED;
uint16_t st_game_encounter_boarding_yield(const STGame *g) ST_ENC_GAME_BANKED;
uint8_t st_game_encounter_trade_direction(const STGame *g) ST_ENC_GAME_BANKED;
uint16_t st_game_encounter_quote(const STGame *g,uint8_t action,uint8_t good) ST_ENC_GAME_BANKED;
uint8_t st_game_encounter_trade(STGame *g,uint8_t action,uint8_t good) ST_ENC_GAME_BANKED;
void st_game_quotes(STGame *g) ST_GAME_BANKED;
uint8_t st_game_buy(STGame *g, uint8_t good, uint16_t amount) ST_GAME_BANKED;
uint8_t st_game_sell(STGame *g, uint8_t good, uint16_t amount) ST_GAME_BANKED;
uint8_t st_game_recycle_cargo(STGame *g, uint8_t good, uint16_t amount) ST_GAME_BANKED;
uint16_t st_game_hold(const STGame *g) ST_GAME_BANKED;
uint8_t st_game_refuel(STGame *g, uint8_t parsecs) ST_GAME_BANKED;
uint8_t st_game_travel(STGame *g, uint8_t destination) ST_GAME_BANKED;
#define ST_BEACON_FEE 750u
/* No destination is represented by ST_SYSTEMS. */
uint8_t st_game_beacon_destination(const STGame *g) ST_GAME_BANKED;
uint8_t st_game_track_port(STGame *g) ST_GAME_BANKED;
uint8_t st_game_beacon_jump(STGame *g) ST_GAME_BANKED;
uint32_t st_game_next_service_cost(const STGame *g) ST_GAME_BANKED;
#define ST_TRAVEL_DEBT_LIMIT 10u
uint32_t st_game_available_loan(const STGame *g) ST_GAME_BANKED;
uint32_t st_game_borrow(STGame *g,uint32_t requested) ST_GAME_BANKED;
uint32_t st_game_repay(STGame *g,uint32_t requested) ST_GAME_BANKED;
uint8_t st_game_cargo_bays(const STGame *g) ST_GAME_BANKED;
uint8_t st_game_has_gadget(const STGame *g,uint8_t item) ST_GAME_BANKED;
uint8_t st_game_fuel_tanks(const STGame *g) ST_GAME_BANKED;
uint8_t st_game_fuel_cost(const STGame *g) ST_GAME_BANKED;
uint8_t st_game_repair(STGame *g, uint16_t points) ST_GAME_BANKED;
int32_t st_game_ship_tradein(const STGame *g) ST_GAME_BANKED;
int32_t st_game_ship_delta(const STGame *g, uint8_t ship_type) ST_GAME_BANKED;
uint8_t st_game_ship_gear_fits(const STGame *g,uint8_t ship_type) ST_GAME_BANKED;
uint8_t st_game_purchase_ship(STGame *g, uint8_t ship_type) ST_GAME_BANKED;
uint8_t st_game_buy_equipment(STGame *g, uint8_t category, uint8_t item) ST_GAME_BANKED;
uint8_t st_game_sell_equipment(STGame *g, uint8_t category, uint8_t slot) ST_GAME_BANKED;
#endif
