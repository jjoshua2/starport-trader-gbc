#ifdef __SDCC
#pragma bank 6
#endif
/* Starport Trader Gnat trading, fuel and warp gameplay slice.
 * Space Trader original: Pieter Spronck (C) 2000-2005, GPL-2.0-or-later.
 * Port diverges until full ship/skill/quest/pirate systems have been added.
 */
#include "lifetime.h"
#include "game.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "scenario_rules.h"
#endif
#ifdef ST_CHALLENGE_LAB
#include "challenge_lab.h"
#endif
#include "bank_rules.h"
#include "crew.h"
#include "recovery.h"
#include "campaign.h"
#include "cargo_quests.h"
#include "boss_quests.h"
#include "experiment.h"
#include "mercenary.h"
#include <string.h>

uint16_t st_game_hold(const STGame *g) ST_GAME_BANKED {
    uint8_t i;
    uint16_t used=0;
    for(i=0;i<ST_GOODS;i++)used+=g->cargo[i];
    return used;
}
/* For q=floor(9*p/10), ceil(10*q/9) is the lower possible p.
 * Only p=10*n+1 shares a discounted quote with its predecessor.
 * A single bit per commodity records that lost information, avoiding
 * ten full price copies and preserving the exact current market RNG. */
static uint16_t clean_quote(const STGame *g,uint8_t good){
    uint32_t sell=g->sell_price[good];
    if(g->police_score>=-5)return (uint16_t)sell;
    return (uint16_t)((sell*100UL+89UL)/90UL+
                      ((g->criminal_quote_bits>>good)&1u));
}
static uint16_t buy_quote(const STGame *g,int32_t base,int32_t sell){
#ifdef ST_CHALLENGE_LAB
    int32_t buy=(base*(int32_t)(113u-g->trader_skill
#ifdef ST_CHALLENGE_LAB
        +((st_lab_mask()&ST_LAB_TRADE_WAR)?3u:0u)
#endif
        ))/100L;
#else
    int32_t buy;
    /* floor(base*(100+premium)/100) = base + floor(base*premium/100).
     * A legal trader has a 1..12 percent premium. Use a word product
     * for ordinary quotes, retaining wide arithmetic for larger ones. */
    if((uint32_t)base<=UINT16_MAX/12u && g->trader_skill>=1u && g->trader_skill<=12u)
        buy=base+((uint16_t)base*(13u-g->trader_skill))/100u;
    else buy=(base*(int32_t)(113u-g->trader_skill))/100L;
#endif
    if(buy<=sell)buy=sell+1L;
    return (uint16_t)buy;
}
static void record_rounding(STGame *g,uint8_t good,uint16_t base){
    if(base%10u==1u)g->criminal_quote_bits|=(uint16_t)(1u<<good);
}
void st_game_refresh_buy_quotes(STGame *g) ST_GAME_BANKED {
    uint8_t good;
    /* Reapply the spread to existing quotes without refreshing stock or RNG. */
    for(good=0u;good<ST_GOODS;good++)
        if(g->buy_price[good])g->buy_price[good]=buy_quote(g,clean_quote(g,good),g->sell_price[good]);
}

void st_game_set_police_score(STGame *g,int16_t score) ST_GAME_BANKED {
    uint8_t good,was_criminal=g->police_score < -5,criminal=score < -5;
    if(was_criminal!=criminal){
        if(criminal){
            g->criminal_quote_bits=0u;
            for(good=0u;good<ST_GOODS;good++){
                uint16_t sell=g->sell_price[good];
                record_rounding(g,good,sell);
                g->sell_price[good]=(uint16_t)((uint32_t)sell*90UL/100UL);
            }
        }else{
            for(good=0u;good<ST_GOODS;good++)g->sell_price[good]=clean_quote(g,good);
            g->criminal_quote_bits=0u;
        }
    }
    g->police_score=score;
    if(was_criminal!=criminal)st_game_refresh_buy_quotes(g);
}

uint8_t st_game_visited(const STGame *g,uint8_t world) ST_GAME_BANKED {
    return g && world<ST_SYSTEMS && (g->visited[world>>3]&(1u<<(world&7u)));
}
void st_game_mark_visited(STGame *g,uint8_t world) ST_GAME_BANKED {
    if(g && world<ST_SYSTEMS)g->visited[world>>3]|=(uint8_t)(1u<<(world&7u));
}
void st_game_quotes(STGame *g) ST_GAME_BANKED {
    uint8_t i;
    STWorldMarket market=g->galaxy.systems[g->current].market;
    g->criminal_quote_bits=0u;
    for(i=0;i<ST_GOODS;i++){
        int32_t raw=st_standard_price(i,market),price;
        uint16_t plus,minus;
        if(raw<=0){g->buy_price[i]=0;g->sell_price[i]=0;continue;}
        /* Same draw assignment as the existing GCC/GBDK ROM. */
        minus=st_random(&g->galaxy,(uint16_t)st_goods[i].variance);
        plus=st_random(&g->galaxy,(uint16_t)st_goods[i].variance);
#ifdef ST_HEADROOM_REFERENCE
        price=st_price_after_event(i,market,plus,minus);
#else
        price=st_price_from_standard(i,market.status,raw,plus,minus);
#endif
        /* Port of original RecalculateBuyPrices: sellers receive the raw
         * quote (minus the criminal penalty), while purchasing costs
         * 1..12% more depending on the trader skill and production tech.
         */
        {
            int32_t sell=st_sell_price(price,g->police_score < -5);
            g->sell_price[i]=(uint16_t)sell;
            if(g->police_score < -5)record_rounding(g,i,(uint16_t)price);
            if(market.tech<st_goods[i].tech_production ||
#ifdef ST_CHALLENGE_LAB
               !st_lab_export_allowed(g->galaxy.systems[g->current].x,i) ||
#endif
               (i==ST_GOOD_CRYSTALS && !st_politics[market.politics].crystals_ok) ||
               (i==ST_GOOD_BLASTERS && !st_politics[market.politics].blasters_ok)){
                g->buy_price[i]=0;
            }else{
                g->buy_price[i]=buy_quote(g,price,sell);
            }
        }
    }
}
uint8_t st_game_effective_skill(const STGame *g,uint8_t skill) ST_GAME_BANKED {
    uint8_t base,bonus=0u;
    if(!g)return 1u;
    if(skill==ST_SKILL_PILOT){
        base=g->commander_pilot;
        if(st_game_has_gadget(g,ST_GADGET_NAVIGATING))bonus+=ST_GADGET_SKILL_BONUS;
        if(st_game_has_gadget(g,ST_GADGET_CLOAKING))bonus+=ST_GADGET_CLOAK_PILOT_BONUS;
    }else if(skill==ST_SKILL_FIGHTER){
        base=g->commander_fighter;
        if(st_game_has_gadget(g,ST_GADGET_TARGETING))bonus=ST_GADGET_SKILL_BONUS;
    }else if(skill==ST_SKILL_TRADER)base=g->commander_trader;
    else if(skill==ST_SKILL_ENGINEER){
        base=g->commander_engineer;
        if(st_game_has_gadget(g,ST_GADGET_AUTO_REPAIR))bonus=ST_GADGET_SKILL_BONUS;
    }else return 1u;
    base=st_mercenary_best(g,skill,base);
    if(skill==ST_SKILL_TRADER && g->campaign_extra.jarek==2u)++base;
    base+=bonus;
    /* Space Trader 1.2.2 Skill.c AdaptDifficulty: +1 on Beginner/Easy,
     * -1 (but minimum 1) on Impossible, unchanged on Normal/Hard.
     */
    if(g->difficulty<=1u)++base;
    else if(g->difficulty==4u && base>1u)--base;
    /* Carry forward the effect of a contract saved by the expanded v7 preview. */
    if(st_crew_has_role(g,skill))base+=ST_CREW_SKILL_BONUS;
    return base>12u+bonus ? 12u+bonus : base;
}
uint8_t st_game_new(STGame *g,uint32_t seed,uint8_t difficulty) ST_GAME_BANKED {
    return st_game_new_commander(g,seed,difficulty,5u,5u,5u,5u);
}
uint8_t st_game_new_commander(STGame *g,uint32_t seed,uint8_t difficulty,
                              uint8_t pilot,uint8_t fighter,uint8_t trader,uint8_t engineer) ST_GAME_BANKED {
#ifdef ST_ACHIEVEMENT_REVIEW
    return st_game_new_commander_budget(g,seed,difficulty,pilot,fighter,trader,engineer,20u);
}
uint8_t st_game_new_commander_budget(STGame *g,uint32_t seed,uint8_t difficulty,
    uint8_t pilot,uint8_t fighter,uint8_t trader,uint8_t engineer,uint8_t budget) ST_GAME_BANKED {
    return st_game_new_commander_scenario(g,seed,difficulty,pilot,fighter,trader,engineer,budget,ST_RULE_CLASSIC);
}
uint8_t st_game_new_commander_scenario(STGame *g,uint32_t seed,uint8_t difficulty,
    uint8_t pilot,uint8_t fighter,uint8_t trader,uint8_t engineer,uint8_t budget,uint8_t rule) ST_GAME_BANKED {
    if(budget<20u || budget>25u || !st_scenario_valid(rule) || (rule==ST_RULE_IMPOSSIBLE_PLUS && difficulty!=4u))return 0u;
#endif
    uint8_t start;
    if(!g || difficulty>=ST_DIFFICULTIES)return 0;
    if(pilot<1u || pilot>10u || fighter<1u || fighter>10u ||
       trader<1u || trader>10u || engineer<1u || engineer>10u ||
       (uint16_t)pilot+fighter+trader+engineer!=
#ifdef ST_CHALLENGE_LAB
           st_lab_skill_budget
#elif defined(ST_ACHIEVEMENT_REVIEW)
           budget
#else
           20u
#endif
       )return 0;
    memset(g,0,sizeof(*g));
    strcpy(g->commander_name,"COMMANDER");
    g->preferences=ST_PREF_DEFAULT;
    if(!st_generate_galaxy(&g->galaxy,seed,difficulty))return 0;
#ifdef ST_ACHIEVEMENT_REVIEW
    g->galaxy.scenario=rule;
    g->career_extension[ST_NG_CAREER_BYTE]=(budget>20u || rule!=ST_RULE_CLASSIC);
#endif
    start=st_find_start(&g->galaxy);
    if(start>=ST_SYSTEMS)return 0;
    g->current=start;g->credits=1000UL;st_game_mark_visited(g,start);
    g->ship_type=ST_SHIP_GNAT;
    g->difficulty=difficulty;
    g->commander_pilot=pilot;
    g->commander_fighter=fighter;
    g->commander_trader=trader;
    g->commander_engineer=engineer;
    g->trader_skill=st_game_effective_skill(g,ST_SKILL_TRADER);
    g->fuel=st_game_fuel_tanks(g);
    g->hull=st_shiptypes[g->ship_type].hull_strength;
    {uint8_t k;
     for(k=0;k<ST_SLOTS;k++){
        g->weapon[k]=-1;g->shield[k]=-1;g->gadget[k]=-1;
     }
     g->weapon[0]=0; /* original starting Gnat has Pulse Laser */
    }
    g->difficulty=difficulty;
    st_game_quotes(g);
    st_campaign_init(g);
    st_mercenary_init(g);
    st_cargo_quests_init(g);
    st_campaign_lottery_init(g);
    st_boss_init(g);
    st_scarab_init(g);
    st_experiment_init(g);
    return 1;
}
/* Palm Cargo.c: leave the requested bays free when buying at a port.
 * A reserve larger than the current free space never discards cargo. */
uint8_t st_game_market_buy_space(const STGame *g) ST_GAME_BANKED {
    uint16_t used=st_game_hold(g)+g->leave_empty,capacity=st_game_cargo_bays(g);
    return used>=capacity ? 0u : (uint8_t)(capacity-used);
}
uint8_t st_game_buy(STGame *g,uint8_t good,uint16_t amount) ST_GAME_BANKED {
    STSystem *sys;
    uint16_t space,avail,qty,price;
    uint32_t spendable=st_game_spendable(g);
    if(good>=ST_GOODS || !amount)return ST_TRADE_NONE;
    /* Palm Cargo.c: only debt strictly above the ceiling bars a port purchase. */
    if(g->debt>ST_BANK_MAX_DEBT_FOR_TRAVEL)return ST_TRADE_DEBT;
    sys=&g->galaxy.systems[g->current];price=g->buy_price[good];
#ifdef ST_ACHIEVEMENT_REVIEW
    /* Enforce even if a stale or externally constructed quote says otherwise. */
    if(!st_scenario_export(g->galaxy.scenario,sys->x,good))return ST_TRADE_NONE;
#endif
    if(!price || !sys->stock[good])return ST_TRADE_NONE;
    space=st_game_market_buy_space(g);
    if(!space)return ST_TRADE_NO_SPACE;
    if(spendable<(uint32_t)price)return ST_TRADE_NO_FUNDS;
    avail=sys->stock[good];
    qty=amount;
    if(qty>avail)qty=avail;
    if(qty>space)qty=space;
    /* Never narrow the huge-credit quotient to 16 bits before clamping. */
    if(spendable/price < qty)qty=(uint16_t)(spendable/price);
    if(!qty)return ST_TRADE_NO_FUNDS;
    g->credits-=(uint32_t)qty*price;
    g->cost_basis[good]+=(uint32_t)qty*price;
    g->cargo[good]+=qty;
    sys->stock[good]-=qty;
    return ST_TRADE_OK;
}
uint8_t st_game_sell(STGame *g,uint8_t good,uint16_t amount) ST_GAME_BANKED {
    uint16_t qty,price,old;
    uint32_t credits,basis;
    if(good>=ST_GOODS || !amount)return ST_TRADE_NONE;
    price=g->sell_price[good];old=g->cargo[good];
    if(!price || !old)return ST_TRADE_NONE;
    qty=amount;
    if(qty>old)qty=old;
    credits=g->credits;basis=g->cost_basis[good];
    g->cost_basis[good]=(g->cost_basis[good]*(old-qty))/old;
    g->cargo[good]-=qty;
    g->credits+=(uint32_t)qty*price;
    if(g->credits>ST_MAX_CREDITS)g->credits=ST_MAX_CREDITS;
    st_lifetime_sale(g,g->credits-credits,basis-g->cost_basis[good]);
    /* Original SellCargo does not immediately return goods to local stock. */
    return ST_TRADE_OK;
}
uint8_t st_game_refuel(STGame *g,uint8_t parsecs) ST_GAME_BANKED {
    uint8_t capacity;
    uint16_t space;
    if(!parsecs)return ST_TRADE_NONE;
    capacity=st_game_fuel_tanks(g);
    if(g->fuel>=capacity)return ST_TRADE_NONE;
    space=(uint16_t)capacity-g->fuel;
    if(parsecs>space)parsecs=(uint8_t)space;
    if(parsecs>g->credits/st_game_fuel_cost(g))
        parsecs=(uint8_t)(g->credits/st_game_fuel_cost(g));
    if(!parsecs)return ST_TRADE_NO_FUNDS;
    g->fuel+=parsecs;g->credits-=(uint32_t)parsecs*st_game_fuel_cost(g);
    return ST_TRADE_OK;
}
static STBank bank_snapshot(const STGame *g){
    STBank b;
    b.credits=g->credits;
    b.debt=g->debt;
    b.police_record=g->police_score;
    b.escape_pod=g->services.escape_pod;
    b.insurance=g->services.insurance;
    b.no_claim=g->services.no_claim;
    return b;
}
static int32_t bank_net_worth(const STGame *g){
    return st_game_ship_tradein(g)+(int32_t)g->credits-(int32_t)g->debt+
           (g->campaign.moon_bought ? (int32_t)ST_EVENT_MOON_PRICE : 0L);
}
uint32_t st_game_available_loan(const STGame *g) ST_GAME_BANKED {
    STBank bank=bank_snapshot(g);
    uint32_t limit=st_bank_available_loan(&bank,bank_net_worth(g));
    uint32_t room=ST_MAX_CREDITS-g->credits;
    return limit<room?limit:room;
}
uint32_t st_game_borrow(STGame *g,uint32_t requested) ST_GAME_BANKED {
    STBank bank=bank_snapshot(g);
    uint32_t amount;
    if(g->credits>=ST_MAX_CREDITS)return 0;
    if(requested>ST_MAX_CREDITS-g->credits)requested=ST_MAX_CREDITS-g->credits;
    amount=st_bank_borrow(&bank,bank_net_worth(g),requested);
    g->credits=bank.credits;g->debt=bank.debt;
    return amount;
}
uint32_t st_game_repay(STGame *g,uint32_t requested) ST_GAME_BANKED {
    STBank bank=bank_snapshot(g);
    uint32_t amount=st_bank_repay(&bank,requested);
    g->credits=bank.credits;g->debt=bank.debt;
    return amount;
}

uint32_t st_game_next_service_cost(const STGame *g) ST_GAME_BANKED {
    return st_crew_wages(g)+st_recovery_premium(g);
}
/* Original ToSpend(): optionally reserve the next day's fees. */
uint32_t st_game_spendable(const STGame *g) ST_GAME_BANKED {
    uint32_t fees;
    if(!(g->preferences&ST_PREF_RESERVE))return g->credits;
    fees=st_game_next_service_cost(g);
    return g->credits>fees?g->credits-fees:0u;
}
static uint8_t travel(STGame *g,uint8_t destination,uint8_t jump,uint8_t dismiss_wild){
    uint8_t wormhole,dist,bank_status,slot;
    STBank bank;
    uint32_t fee,services;
    uint16_t wages;
    int32_t ship_value;
    if(g->game_over || destination>=ST_SYSTEMS || destination==g->current)return ST_TRAVEL_INVALID;
    if(jump && (g->experiment_status!=ST_EX_READY || g->encounter.active))return ST_TRAVEL_INVALID;
    if(g->wild.status==1u && !st_campaign_wild_armed(g) && !dismiss_wild)return ST_TRAVEL_WILD_UNARMED;
    wormhole=st_is_wormhole_route(&g->galaxy,g->current,destination);
    dist=st_travel_distance(&g->galaxy.systems[g->current],
                              &g->galaxy.systems[destination]);
    if(!wormhole && !jump){
        if(dist>st_game_fuel_tanks(g))return ST_TRAVEL_TOO_FAR;
        if(dist>g->fuel)return ST_TRAVEL_NO_FUEL;
    }
    fee=wormhole?(uint32_t)st_game_fuel_cost(g)*25u:0u;
    /* Atomic preflight: failed travel must not change credits/fuel/debt. */
    bank=bank_snapshot(g);
    wages=st_crew_wages(g);
    ship_value=st_recovery_ship_value(g);
    services=wages+st_bank_insurance_daily(&bank,ship_value);
    bank_status=st_bank_charge_travel(&bank,ship_value,wages,fee);
    if(bank_status==ST_BANK_NOT_ALLOWED)return ST_TRAVEL_DEBT_LIMIT;
    if(bank_status!=ST_BANK_OK)return ST_TRAVEL_NO_FUNDS;
    /* A confirmed departure may dismiss Wild, but a failed preflight may not. */
    if(dismiss_wild && g->wild.status==1u && !st_campaign_wild_armed(g))g->wild.status=0u;
    g->news_paid=0u;g->port_news=0u;g->experiment_news=0u;g->rare_news=0u;g->marie_pending=0u;
    g->galaxy.systems[g->current].countdown=(uint8_t)(3u+g->difficulty);
    if(!jump){
        g->credits=bank.credits;g->debt=bank.debt;
        g->services.no_claim=bank.no_claim;
        if(services>UINT32_MAX-g->services.fees_paid)g->services.fees_paid=UINT32_MAX;
        else g->services.fees_paid+=services;
        if(!wormhole)g->fuel-=dist;
        /* Match arrest and rescue at the save format's day limit.
         * The voyage and all active deadlines still advance. */
        if(g->days<UINT16_MAX)++g->days;
        st_campaign_advance(g);
        st_experiment_advance(g,1u);
    }else{
        /* Same original debt/service preflight, but no actual day, fuel,
         * tax, interest, wages or insurance charge. Consume only on success. */
        g->experiment_status=ST_EX_USED;
        g->experiment_news=ST_EX_NEWS_JUMP;
    }
    st_boss_advance(g);
    st_cargo_quests_depart_elapsed(g,(uint8_t)!jump);
    destination=st_experiment_redirect(g,destination);
    /* Traveler.c: good standing fades toward clean every third day;
     * criminal standing improves on the original difficulty cadence.
     * Quotes are regenerated for the destination below. */
    if(g->police_score>0 && g->days%3u==0u)--g->police_score;
    else if(g->police_score< -5 && (g->difficulty<=2u || g->days%g->difficulty==0u))
        ++g->police_score;
    for(slot=0;slot<ST_SLOTS;slot++){
        int8_t shield=g->shield[slot];
        g->shield_strength[slot]=shield>=0 && (uint8_t)shield<ST_SHIELDS
            ? st_shields[(uint8_t)shield].power : 0u;
    }
    st_lifetime_increment(g,ST_VOYAGES);
    g->current=destination;st_game_mark_visited(g,destination);
    st_advance_worlds(&g->galaxy,g->difficulty);
    st_game_quotes(g);
    /* Palm DoWarp sets ArrivedViaWormhole before Travel may redirect
     * WarpSystem through a fabric rip. Scarab checks the actual arrival
     * system and that unchanged voyage flag, not the requested target. */
    st_game_begin_encounter_route_via(g,(uint8_t)(wormhole || jump));
    return ST_TRADE_OK;
}
uint8_t st_game_travel(STGame *g,uint8_t destination) ST_GAME_BANKED {return travel(g,destination,0u,0u);}
uint8_t st_game_singularity(STGame *g,uint8_t destination) ST_GAME_BANKED {return travel(g,destination,1u,0u);}

uint8_t st_game_travel_dismiss_wild(STGame *g,uint8_t destination,uint8_t jump) ST_GAME_BANKED {
    return travel(g,destination,jump,1u);
}
