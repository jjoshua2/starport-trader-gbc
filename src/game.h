/* Controller-neutral gameplay state. Copyright 2026 Starport Trader contributors.
 * Original Space Trader rules by Pieter Spronck, GPL-2.0-or-later.
 * PREVIEW: Gnat trading/fuel/galaxy only. Quests/combat/loans not yet ported.
 */
#ifndef STARPORT_GAME_H
#define STARPORT_GAME_H
#ifdef ST_ACHIEVEMENT_REVIEW
#include "frontier_state.h"
#endif
#include "galaxy.h"
#include "ship_catalog.h"
#include "score_rules.h"
#ifdef __SDCC
#define ST_GAME_BANKED __banked
#else
#define ST_GAME_BANKED
#endif
#include "encounter_game.h"
/* Original flight preferences; bit order also drives the options screen. */
#define ST_PREF_AUTO_FUEL       (1u<<0)
#define ST_PREF_AUTO_REPAIR     (1u<<1)
#define ST_PREF_IGNORE_POLICE   (1u<<2)
#define ST_PREF_IGNORE_PIRATES  (1u<<3)
#define ST_PREF_IGNORE_TRADERS  (1u<<4)
#define ST_PREF_IGNORE_ORBIT    (1u<<5)
#define ST_PREF_RESERVE         (1u<<6)
#define ST_PREF_NEWS_AUTO       (1u<<7)
#define ST_PREF_PRICE_DIFF      (1u<<8)
#define ST_PREF_LOAN_REMIND     (1u<<9)
#define ST_PREF_CONTINUOUS      (1u<<10)
#define ST_PREF_COUNT 11u
#define ST_LEAVE_EMPTY_MAX 99u
#define ST_LIFETIME_BYTES 10u
/* Additive flags: all existing schema-16 preferences decode as Medium.
 * Only the three legal values below are accepted; no layout change. */
#define ST_PREF_SPEED_MASK (3u<<11)
#define ST_PREF_SPEED_FAST (1u<<11)
#define ST_PREF_SPEED_SLOW (2u<<11)
#define ST_PREF_MASK 0x1fffu
/* Zero-initialized Balanced safety: 35% hull, both observed-event stops.
 * Stored independently of the speed preference and NG+ extension. */
#define ST_COMBAT_HULL_MASK 3u
#define ST_COMBAT_HULL_35 0u
#define ST_COMBAT_HULL_15 1u
#define ST_COMBAT_HULL_25 2u
#define ST_COMBAT_HULL_50 3u
#define ST_COMBAT_NO_SHIELD_STOP 4u
#define ST_COMBAT_NO_HEAVY_STOP 8u
#define ST_COMBAT_OPTIONS_MASK 15u
enum { ST_AUTO_PAUSE_NONE,ST_AUTO_PAUSE_HULL,ST_AUTO_PAUSE_SHIELD,ST_AUTO_PAUSE_HEAVY };
#define ST_PREF_DEFAULT (ST_PREF_IGNORE_POLICE|ST_PREF_LOAN_REMIND)
/* Per-career landing reminder. Older cartridges leave this byte zero. */
#define ST_POD_TIP_BYTE 3u
#define ST_POD_SNOOZE 10u
#define ST_POD_MUTED 255u
#define ST_SERVICE_TIP_BYTE 0u
#define ST_QUEST_PIN_BYTE 2u /* stable objective ID, zero in earlier saves */
#ifdef ST_ACHIEVEMENT_REVIEW
/* Cached from the immutable, profile-authorized starting allocation.
 * The shop cursor skips the quest-only fuel compactor. */
#define ST_NG_CAREER_BYTE 1u
#define ST_GADGET_OFFERS(g) (ST_BUYABLE_GADGETS+(g)->career_extension[ST_NG_CAREER_BYTE])
#define ST_SHOP_ITEM(cat,index) (((cat)==ST_EQUIP_GADGET && (index)==ST_BUYABLE_GADGETS)?ST_GADGET_SMUGGLER:(index))
#else
#define ST_GADGET_OFFERS(g) ST_BUYABLE_GADGETS
#define ST_SHOP_ITEM(cat,index) (index)
#endif
/* Two 3-bit counters: 0..2 uses, 3 offer pending, 4 answered/known. */
#define ST_SERVICE_TIP_PENDING 3u
#define ST_SERVICE_TIP_KNOWN 4u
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
#define ST_TRADE_DEBT 12
#define ST_EQUIP_WEAPON 0u
#define ST_EQUIP_SHIELD 1u
#define ST_EQUIP_GADGET 2u
typedef struct {
    uint32_t fees_paid; /* Lifetime crew wages and insurance premiums. */
    uint16_t no_claim;
    uint8_t crew_roles,escape_pod,insurance;
} STShipServices;

/* Sparse one-time event locations, plus persistent quest flags. */
#define ST_CAMPAIGN_LOCATIONS 16u
typedef struct {
    uint8_t locations[ST_CAMPAIGN_LOCATIONS]; /* 255 = absent or consumed */
    uint8_t moon_bought,medicine,artifact;
} STCampaign;
/* Jarek and Gemulon quest state. */
typedef struct {
    uint8_t jarek_location,invasion_location,jarek,invasion;
} STCampaignExtra;

/* 29 ordinary named Palm mercenaries; Zeethibal is reserved for Wild's quest.
 * Store only immutable home worlds and a packed pair of skill bytes per
 * member, plus the two hired IDs. Zero denotes an empty berth. */
#define ST_MERCENARIES 29u
#define ST_MERC_ZEETHIBAL 30u
#define ST_MERC_SLOTS 2u
typedef struct {
    uint8_t home[ST_MERCENARIES];
    uint8_t skills[ST_MERC_ZEETHIBAL][2]; /* Includes the initially hidden Zeethibal. */
    uint8_t aboard[ST_MERC_SLOTS];
} STMercenaryRoster;
typedef struct {
    uint8_t location,status,zeethibal[2];
} STWildQuest;

#define ST_CARGO_QUEST_LOCATIONS 5u
typedef struct {
    uint8_t locations[ST_CARGO_QUEST_LOCATIONS];
    uint8_t reactor,tribbles[3],arrival_pending,notice;
} STCargoQuests;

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
    uint32_t kills; /* Original aggregate of pirate, police and trader kills. */
    char commander_name[ST_SCORE_MAX_NAME+1u];
    uint8_t game_over;
    STShipServices services;
    STCampaign campaign;
    uint8_t news_paid; /* Newspaper purchased during this port visit. */
    uint32_t port_news; /* Persistent scripted events for the current edition. */
    STCampaignExtra campaign_extra;
    STMercenaryRoster mercenaries;
    STWildQuest wild;
    STCargoQuests cargo_quests;
    /* One bit per commodity recovers the ambiguous inverse of floor(0.9*p). */
    uint16_t criminal_quote_bits;
    uint8_t lottery_location; /* Original starting-port reward; 255 = absent/claimed. */
    /* Space Monster and Dragonfly quest state. */
    uint8_t monster_offer,dragonfly_offer,monster_status,dragonfly_status,monster_hull_bytes[2];
    /* Scarab: safe wormhole exit, recruitment port and mission state. */
    uint8_t scarab_offer,scarab_exit,scarab_status;
    uint8_t experiment_offer,experiment_status,rip_probability,experiment_news;
    uint8_t rare_seen,marie_pending,rare_news;
    uint8_t visited[(ST_SYSTEMS+7u)/8u];
    /* Service tips at 0, NG+ at 1, quest pin at 2. Reserve 3..15. */
    uint8_t career_extension[16];
    uint16_t preferences; /* User-selected flight options. */
    uint8_t leave_empty; /* Palm LeaveEmpty: ordinary market buys only. */
    uint8_t combat_options; /* Independent observable safety preferences. */
    uint8_t lifetime[ST_LIFETIME_BYTES]; /* Per-player counters, see lifetime.h. */
#ifdef ST_ACHIEVEMENT_REVIEW
    STFrontier frontier;
#endif
} STGame;
#define ST_SKILL_PILOT 0u
#define ST_SKILL_FIGHTER 1u
#define ST_SKILL_TRADER 2u
#define ST_SKILL_ENGINEER 3u
uint8_t st_loadout_skill(const STGame *g,uint8_t skill,const int8_t *gadgets) ST_GAME_BANKED;
uint8_t st_loadout_has(const int8_t *gadgets,uint8_t item) ST_GAME_BANKED;
uint8_t st_game_effective_skill(const STGame *g,uint8_t skill) ST_GAME_BANKED;
uint8_t st_game_new_commander(STGame *g,uint32_t seed,uint8_t difficulty,
                              uint8_t pilot,uint8_t fighter,uint8_t trader,uint8_t engineer) ST_GAME_BANKED;
uint8_t st_game_new(STGame *g, uint32_t seed, uint8_t difficulty) ST_GAME_BANKED;
#ifdef ST_ACHIEVEMENT_REVIEW
/* Caller must authorize the budget against the selected profile first. */
uint8_t st_game_new_commander_budget(STGame *g,uint32_t seed,uint8_t difficulty,
    uint8_t pilot,uint8_t fighter,uint8_t trader,uint8_t engineer,uint8_t budget) ST_GAME_BANKED;
/* Internal constructor; selected-profile authorization is in achievement_live. */
uint8_t st_game_new_commander_scenario(STGame *g,uint32_t seed,uint8_t difficulty,
    uint8_t pilot,uint8_t fighter,uint8_t trader,uint8_t engineer,uint8_t budget,uint8_t rule) ST_GAME_BANKED;
#endif
void st_game_repair_tick(STGame *g,uint8_t engineer_roll) ST_GAME_BANKED;
uint8_t st_game_og_reward(STGame *g) ST_GAME_BANKED;
void st_game_finish_arrival(STGame *g) ST_GAME_BANKED;
void st_game_begin_encounter_route(STGame *g) ST_ENC_GAME_BANKED;
void st_game_begin_encounter_route_via(STGame *g,uint8_t wormhole) ST_ENC_GAME_BANKED;
uint8_t st_game_encounter_next(STGame *g) ST_ENC_GAME_BANKED;
uint8_t st_game_encounter_action(STGame *g,uint8_t action) ST_ENC_GAME_BANKED;
/* Transient receipt for the last action call, cleared even on refusal.
 * Actual capped pirate bounty before route/arrival costs; not save state.
 * A prepared auto action is private: UI must publish only on reveal. */
uint16_t st_game_encounter_paid_bounty(void) ST_ENC_GAME_BANKED;
/* Accepted encounter events are captured before advancing the route. */
typedef struct { uint16_t escape_hull,escape_max_hull; uint8_t hostile_escape,opponent_destroyed; } STEncounterEvidence;
#if defined(ST_ACHIEVEMENT_LAB) || defined(ST_ACHIEVEMENT_REVIEW)
uint8_t st_game_encounter_action_evidence(STGame *g,uint8_t action,STEncounterEvidence *evidence) ST_ENC_GAME_BANKED;
#endif
uint8_t st_game_encounter_needs_confirmation(const STGame *g,uint8_t action) ST_ENC_GAME_BANKED;
enum { ST_ENC_READY,ST_ENC_UNAVAILABLE,ST_ENC_NO_WEAPONS,ST_ENC_NO_CREDITS };
/* Read-only preflight for visible weapon/cash restrictions. Contact-specific
 * action rules are still validated by the transaction, without menu filtering. */
uint8_t st_game_encounter_action_status(const STGame *g,uint8_t action) ST_ENC_GAME_BANKED;
uint8_t st_game_encounter_back_action(const uint8_t actions[4],uint8_t count) ST_ENC_GAME_BANKED;
uint8_t st_game_encounter_action_index(const uint8_t actions[4],uint8_t count,uint8_t action) ST_ENC_GAME_BANKED;
uint8_t st_game_encounter_round_focus(const STGame *g,uint8_t action) ST_ENC_GAME_BANKED;
/* UI continuation only: no mutation, RNG draw, or new encounter decision. */
uint8_t st_game_encounter_can_repeat(const STGame *g,uint8_t action) ST_ENC_GAME_BANKED;
uint8_t st_game_auto_hull_percent(const STGame *g) ST_ENC_GAME_BANKED;
uint16_t st_game_shield_total(const STGame *g,uint8_t capacity) ST_ENC_GAME_BANKED;
uint8_t st_game_auto_pause(const STGame *g,uint16_t before_hull,uint16_t before_shields) ST_ENC_GAME_BANKED;
void st_game_combat_preset(STGame *g,uint8_t preset) ST_ENC_GAME_BANKED;
#define ST_AUTO_FAST_FRAMES 14u
uint8_t st_game_auto_period(const STGame *g) ST_ENC_GAME_BANKED;
void st_game_cycle_auto_speed(STGame *g,uint8_t forward) ST_ENC_GAME_BANKED;
#ifdef ST_ACHIEVEMENT_REVIEW
uint8_t st_game_can_conceal(const STGame *g) ST_ENC_GAME_BANKED;
#endif
/* Fine if detected at an ordinary inspection, before any arrest. */
uint16_t st_game_inspection_fine(const STGame *g) ST_ENC_GAME_BANKED;
uint16_t st_game_encounter_bribe(const STGame *g) ST_ENC_GAME_BANKED;
uint16_t st_game_encounter_boarding_yield(const STGame *g) ST_ENC_GAME_BANKED;
uint16_t st_game_encounter_plunder_limit(const STGame *g,uint8_t good) ST_ENC_GAME_BANKED;
uint8_t st_game_encounter_plunder(STGame *g,uint8_t good,uint16_t amount) ST_ENC_GAME_BANKED;
uint8_t st_game_encounter_wreck_good(const STGame *g) ST_ENC_GAME_BANKED;
uint8_t st_game_encounter_can_surrender(const STGame *g) ST_ENC_GAME_BANKED;
uint8_t st_game_surrender_loses_wild(const STGame *g) ST_ENC_GAME_BANKED;
uint16_t st_game_encounter_blackmail(const STGame *g) ST_ENC_GAME_BANKED;
uint8_t st_game_encounter_can_jettison(const STGame *g) ST_ENC_GAME_BANKED;
uint8_t st_game_encounter_options(const STGame *g,uint8_t actions[4],uint8_t *selected) ST_ENC_GAME_BANKED;
uint8_t st_game_encounter_select_good(const STGame *g,uint8_t action,uint8_t direction,uint8_t next,uint8_t *selected) ST_ENC_GAME_BANKED;
uint8_t st_game_encounter_jettison(STGame *g,uint8_t good,uint16_t amount) ST_ENC_GAME_BANKED;
uint8_t st_game_choose_orbit_offer(const STGame *g,uint16_t die) ST_ENC_GAME_BANKED;
uint8_t st_game_encounter_trade_direction(const STGame *g) ST_ENC_GAME_BANKED;
uint16_t st_game_encounter_quote(const STGame *g,uint8_t action,uint8_t good) ST_ENC_GAME_BANKED;
uint16_t st_game_encounter_trade_limit(const STGame *g,uint8_t action,uint8_t good) ST_ENC_GAME_BANKED;
uint8_t st_game_encounter_trade_amount(STGame *g,uint8_t action,uint8_t good,uint16_t amount) ST_ENC_GAME_BANKED;
uint8_t st_game_encounter_trade(STGame *g,uint8_t action,uint8_t good) ST_ENC_GAME_BANKED;
void st_game_quotes(STGame *g) ST_GAME_BANKED;
/* Regional export restrictions apply at ports only. Orbital offers and
 * quote refreshes use the unmasked cached price. Classic builds retain
 * their original direct access with no extra banked call. */
#ifdef ST_ACHIEVEMENT_REVIEW
uint16_t st_game_port_buy_price(const STGame *g,uint8_t good) ST_GAME_BANKED;
#else
#define st_game_port_buy_price(g,good) ((g)->buy_price[(good)])
#endif
uint8_t st_game_visited(const STGame *g,uint8_t world) ST_GAME_BANKED;
void st_game_mark_visited(STGame *g,uint8_t world) ST_GAME_BANKED;
/* Set the police record and update current quotes when its price band changes. */
void st_game_set_police_score(STGame *g,int16_t score) ST_GAME_BANKED;
uint8_t st_game_buy(STGame *g, uint8_t good, uint16_t amount) ST_GAME_BANKED;
uint8_t st_game_sell(STGame *g, uint8_t good, uint16_t amount) ST_GAME_BANKED;
uint16_t st_game_hold(const STGame *g) ST_GAME_BANKED;
uint8_t st_game_market_buy_space(const STGame *g) ST_GAME_BANKED;
uint8_t st_game_refuel(STGame *g, uint8_t parsecs) ST_GAME_BANKED;
uint8_t st_game_travel(STGame *g, uint8_t destination) ST_GAME_BANKED;
uint8_t st_game_singularity(STGame *g,uint8_t destination) ST_GAME_BANKED;
uint8_t st_game_travel_dismiss_wild(STGame *g,uint8_t destination,uint8_t jump) ST_GAME_BANKED;
uint32_t st_game_next_service_cost(const STGame *g) ST_GAME_BANKED;
uint32_t st_game_spendable(const STGame *g) ST_GAME_BANKED;
uint8_t st_game_should_skip_contact(const STGame *g) ST_GAME_BANKED;
#define ST_TRAVEL_DEBT_LIMIT 10u
#define ST_TRAVEL_WILD_UNARMED 11u
uint32_t st_game_available_loan(const STGame *g) ST_GAME_BANKED;
uint32_t st_game_borrow(STGame *g,uint32_t requested) ST_GAME_BANKED;
uint32_t st_game_repay(STGame *g,uint32_t requested) ST_GAME_BANKED;
uint8_t st_game_cargo_bays(const STGame *g) ST_GAME_BANKED;
/* Read-only capacity with a proposed loadout, including reserved bays. */
uint8_t st_loadout_bays(const STGame *g,uint8_t hull,const int8_t *gadgets) ST_GAME_BANKED;
uint8_t st_loadout_fuel(uint8_t hull,const int8_t *gadgets) ST_GAME_BANKED;
void st_ship_planned_gadgets(const STGame *g,uint8_t next,uint8_t keep,int8_t *out) ST_GAME_BANKED;
uint8_t st_game_has_gadget(const STGame *g,uint8_t item) ST_GAME_BANKED;
uint8_t st_game_fuel_tanks(const STGame *g) ST_GAME_BANKED;
uint16_t st_game_hull_max(const STGame *g) ST_GAME_BANKED;
uint8_t st_game_fuel_cost(const STGame *g) ST_GAME_BANKED;
uint8_t st_game_repair(STGame *g, uint16_t points) ST_GAME_BANKED;
int32_t st_game_ship_tradein(const STGame *g) ST_GAME_BANKED;
int32_t st_game_ship_without_cargo(const STGame *g,uint8_t insured) ST_GAME_BANKED;
/* Copies retained in existing slot order; excess rare gear is sold. */
uint8_t st_game_ship_transfer_count(const STGame *g,uint8_t ship_type,uint8_t category) ST_GAME_BANKED;
/* One bit per category with room for at least one rare item. */
uint8_t st_game_ship_transfer_mask(const STGame *g,uint8_t ship_type) ST_GAME_BANKED;
/* Price is also available for offers blocked by debt or insufficient cash. */
uint8_t st_game_ship_offer(const STGame *g,uint8_t next,uint8_t keep,int32_t *delta) ST_GAME_BANKED;
int32_t st_game_ship_delta_selected(const STGame *g,uint8_t ship_type,uint8_t keep) ST_GAME_BANKED;
uint8_t st_game_purchase_ship_selected(STGame *g,uint8_t ship_type,uint8_t keep) ST_GAME_BANKED;
int32_t st_game_ship_delta(const STGame *g, uint8_t ship_type) ST_GAME_BANKED;
/* Whether every rare item fits, without selling any excess copies. */
uint8_t st_game_ship_gear_fits(const STGame *g,uint8_t ship_type) ST_GAME_BANKED;
uint8_t st_game_purchase_ship(STGame *g, uint8_t ship_type) ST_GAME_BANKED;
/* Read-only eligibility check, shared with the actual purchase. */
uint8_t st_game_equipment_buy_status(const STGame *g, uint8_t category, uint8_t item) ST_GAME_BANKED;
uint8_t st_game_buy_equipment(STGame *g, uint8_t category, uint8_t item) ST_GAME_BANKED;
/* Read-only authoritative sale status and actual credited proceeds. */
uint8_t st_game_equipment_sell_quote(const STGame *g,uint8_t category,uint8_t slot,uint32_t *refund) ST_GAME_BANKED;
uint8_t st_game_sell_equipment(STGame *g, uint8_t category, uint8_t slot) ST_GAME_BANKED;
#endif
