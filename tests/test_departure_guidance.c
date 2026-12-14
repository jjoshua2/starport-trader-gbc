/* Truthful, read-only port guidance and generated full-tank connectivity.
 * Synthetic geometry below is only a defensive host test, never a claim
 * that a supported full-tank ship can be stranded in a generated galaxy.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#include "departure_guidance.h"
#include "map_projection.h"
#include "bank_rules.h"
#include "experiment.h"
#include "recovery.h"
#ifdef ST_ACHIEVEMENT_REVIEW
#include "scenario_rules.h"
/* This controller-free host harness owns no profile legacy journal.
 * The map oracle links quest_targets but never exercises survey pins. */
uint8_t st_ach_live_legacy_target(const STGame *g,uint8_t *report){
    (void)g;
    if(report)*report=0u;
    return ST_SYSTEMS;
}
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

static STGame game,before,filled;
static STDepartureGuidance guidance;
static STServiceQuote quote;

static void fresh(void){
    assert(st_game_new(&game,384109UL,2u));
    memset(game.cargo,0,sizeof(game.cargo));
    memset(game.cost_basis,0,sizeof(game.cost_basis));
}
static void no_gear(void){
    memset(game.weapon,-1,sizeof(game.weapon));
    memset(game.shield,-1,sizeof(game.shield));
    memset(game.gadget,-1,sizeof(game.gadget));
    memset(game.shield_strength,0,sizeof(game.shield_strength));
}
static void check_text(const char *actual,const char *expected){
    assert(strlen(actual)<=ST_GUIDANCE_COLUMNS);
    if(strcmp(actual,expected))fprintf(stderr,"guidance: expected [%s], got [%s]\n",expected,actual);
    assert(!strcmp(actual,expected));
}
static void service(uint8_t mode,const char *reason,const char *hint){
    before=game;
    st_game_service_quote(&game,mode,&quote);
    st_departure_service_guidance(&game,mode,&quote,&guidance);
    assert(!memcmp(&game,&before,sizeof(game)));
    check_text(guidance.reason,reason);check_text(guidance.hint,hint);
}
static void map(const char *reason,const char *hint){
    before=game;
    st_departure_map_guidance(&game,&guidance);
    assert(!memcmp(&game,&before,sizeof(game)));
    check_text(guidance.reason,reason);check_text(guidance.hint,hint);
}
static void funds(uint8_t status,uint32_t required,const char *hint){
    before=game;
    st_departure_voyage_hint(&game,status,required,guidance.hint);
    assert(!memcmp(&game,&before,sizeof(game)));
    check_text(guidance.hint,hint);
}

static void test_selected_service(void){
    fresh();game.credits=25u;game.fuel=9u;game.hull=80u;
    service(ST_SERVICE_BOTH,"Up/Dn: Choose","");
    assert(st_game_service_apply(&game,ST_SERVICE_BOTH));
    assert(!game.credits && game.fuel==14u && game.hull==95u);
    service(ST_SERVICE_BOTH,"Cannot afford repair","Bank: Borrow");
    service(ST_SERVICE_REPAIR,"Cannot afford repair","Bank: Borrow");
    service(ST_SERVICE_FUEL,"Tank already full","");
    assert(st_game_borrow(&game,500u)==500u);
    assert(st_game_service_apply(&game,ST_SERVICE_REPAIR));
    assert(game.credits==495u && game.hull==100u);
    service(ST_SERVICE_BOTH,"Ship fully serviced","");
    game.fuel=9u;game.credits=0u;
    service(ST_SERVICE_REPAIR,"Hull already sound","");
    service(ST_SERVICE_FUEL,"Cannot afford fuel","Bank: Borrow");
    game.hull=80u;
    service(ST_SERVICE_BOTH,"Need service credits","Bank: Borrow");
    /* A manually selected service does not reserve the next voyage fees. */
    game.preferences|=ST_PREF_RESERVE;game.services.insurance=game.services.escape_pod=1u;
    game.credits=2u;
    assert(!st_game_spendable(&game));
    service(ST_SERVICE_FUEL,"Up/Dn: Choose","");
    game.encounter.active=1u;
    service(ST_SERVICE_FUEL,"Service unavailable","");
}

static void test_funding_boundaries(void){
    uint32_t loan,refund;
    STVoyagePreview preview;
    fresh();no_gear();game.credits=0u;
    loan=st_game_available_loan(&game);assert(loan);
    funds(ST_TRAVEL_NO_FUNDS,loan,"Bank: Borrow");
    funds(ST_TRAVEL_NO_FUNDS,loan+1u,"More credits needed");
    /* Neither a small current sale nor a small loan is a sufficient
     * individual action; do not promise their combined future value. */
    game.cargo[ST_GOOD_WATER]=1u;game.sell_price[ST_GOOD_WATER]=1u;
    funds(ST_TRAVEL_NO_FUNDS,loan+1u,"More credits needed");
    game.cargo[ST_GOOD_WATER]=2u;game.sell_price[ST_GOOD_WATER]=50u;
    game.debt=1000u;assert(!st_game_available_loan(&game));
    funds(ST_TRAVEL_NO_FUNDS,100u,"Market: Sell cargo");
    funds(ST_TRAVEL_NO_FUNDS,101u,"More credits needed");
    game.sell_price[ST_GOOD_WATER]=0u;
    funds(ST_TRAVEL_NO_FUNDS,1u,"More credits needed");
    game.weapon[0]=0;
    assert(st_game_equipment_sell_quote(&game,ST_EQUIP_WEAPON,0u,&refund)==ST_TRADE_OK);
    funds(ST_TRAVEL_NO_FUNDS,refund,"Shipyard: Sell gear");
    funds(ST_TRAVEL_NO_FUNDS,refund+1u,"More credits needed");
    game.wild.status=1u;
    funds(ST_TRAVEL_NO_FUNDS,1u,"More credits needed");
    game.wild.status=0u;game.weapon[0]=-1;game.gadget[0]=ST_GADGET_FUEL_COMPACTOR;
    game.debt=25000u;assert(!st_game_available_loan(&game));
    funds(ST_TRAVEL_NO_FUNDS,1u,"More credits needed");

    /* Debt repayment must leave the exact mandatory cash, not reserve
     * interest (which the original rules may add to debt). */
    fresh();no_gear();game.current=game.galaxy.wormholes[0];game.fuel=0u;
    game.debt=ST_BANK_MAX_DEBT_FOR_TRAVEL+1u;game.credits=50u;
    st_map_voyage_preview(&game,game.galaxy.wormholes[1],0u,&preview);
    assert(preview.status==ST_TRAVEL_DEBT_LIMIT && preview.required_cash==50u);
    funds(preview.status,preview.required_cash,"More credits needed");
    game.credits=51u;
    funds(preview.status,preview.required_cash,"Bank: Repay debt");
    assert(st_game_repay(&game,1u)==1u);
    st_map_voyage_preview(&game,game.galaxy.wormholes[1],0u,&preview);
    assert(preview.status==ST_TRADE_OK && preview.debt_added>0u);
    funds(preview.status,preview.required_cash,"");

    game.debt=1000u;game.credits=49u;game.cargo[ST_GOOD_WATER]=1u;
    game.sell_price[ST_GOOD_WATER]=1u;
    st_map_voyage_preview(&game,game.galaxy.wormholes[1],0u,&preview);
    assert(preview.status==ST_TRAVEL_NO_FUNDS);
    funds(preview.status,preview.required_cash,"Market: Sell cargo");
    assert(st_game_sell(&game,ST_GOOD_WATER,1u)==ST_TRADE_OK);
    st_map_voyage_preview(&game,game.galaxy.wormholes[1],0u,&preview);
    assert(preview.status==ST_TRADE_OK);
}

/* Isolate rounding/refill/range edges without claiming these coordinates
 * were produced by the normal galaxy generator. */
static void geometry(uint8_t x,uint8_t y){
    uint8_t i;
    game.current=0u;
    for(i=0u;i<ST_SYSTEMS;i++){game.galaxy.systems[i].x=100u;game.galaxy.systems[i].y=100u;}
    game.galaxy.systems[0].x=game.galaxy.systems[0].y=0u;
    game.galaxy.systems[1].x=x;game.galaxy.systems[1].y=y;
    for(i=0u;i<ST_WORMHOLES;i++)game.galaxy.wormholes[i]=i+2u;
}
static void test_refill_fees(void){
    uint32_t fees,cost;
    STVoyagePreview preview;
    fresh();geometry(6u,0u);game.fuel=0u;game.credits=12u;
    map("Fuel below range","Service Ship: Refuel");
    assert(st_game_service_apply(&game,ST_SERVICE_FUEL));
    assert(st_map_is_reachable(&game,1u));
    st_map_voyage_preview(&game,1u,0u,&preview);assert(preview.status==ST_TRADE_OK);

    /* Mosquito with its starting pulse laser crosses a premium boundary
     * when refuelled: the pre-fill premium is insufficient afterward. */
    fresh();geometry(6u,0u);game.ship_type=3u;
    game.hull=st_game_hull_max(&game);game.fuel=0u;
    game.services.escape_pod=game.services.insurance=1u;
    filled=game;filled.fuel=st_game_fuel_tanks(&filled);
    fees=st_game_next_service_cost(&filled);
    assert(fees>st_game_next_service_cost(&game));
    cost=(uint32_t)filled.fuel*st_game_fuel_cost(&game);
    game.credits=cost+fees-1u;
    st_game_service_quote(&game,ST_SERVICE_FUEL,&quote);
    assert(quote.fuel==filled.fuel && game.credits-quote.fuel_cost==fees-1u);
    map("Fuel below range","Bank: Borrow");
    ++game.credits;map("Fuel below range","Service Ship: Refuel");
    assert(st_game_service_apply(&game,ST_SERVICE_FUEL));
    assert(game.credits==fees && st_game_next_service_cost(&game)==fees);
    st_map_voyage_preview(&game,1u,0u,&preview);assert(preview.status==ST_TRADE_OK);

    game=filled;game.fuel=0u;game.debt=ST_BANK_MAX_DEBT_FOR_TRAVEL+1u;
    game.credits=cost+fees+1u;
    map("Fuel below range","Bank: Repay debt");
    assert(st_game_repay(&game,1u)==1u);
    map("Fuel below range","Service Ship: Refuel");
}
static void test_defensive_range(void){
    int32_t delta;
    fresh();no_gear();geometry(14u,3u);game.fuel=14u;game.credits=10000u;
    assert(st_within_travel_range(&game.galaxy.systems[0],&game.galaxy.systems[1],14u));
    map("Route in fuel range","Review voyage costs");
    geometry(14u,4u);
    assert(!st_within_travel_range(&game.galaxy.systems[0],&game.galaxy.systems[1],14u));
    game.galaxy.systems[0].market.tech=4u;
    assert(st_game_ship_offer(&game,0u,0u,&delta)==ST_TRADE_OK);
    map("Tank range too short","Shipyard: Buy ship");
    assert(st_game_purchase_ship_selected(&game,0u,0u)==ST_TRADE_OK);
    assert(st_map_is_reachable(&game,1u));
    fresh();no_gear();geometry(14u,4u);game.fuel=14u;game.credits=0u;
    game.galaxy.systems[0].market.tech=0u;
    map("Tank range too short","No suitable hull now");
    game.experiment_status=ST_EX_READY;
    map("Tank range too short","Galaxy: Singularity");
    game.debt=ST_BANK_MAX_DEBT_FOR_TRAVEL+1u;
    map("Tank range too short","No suitable hull now");
}

static void test_generated_range(void){
    static const uint32_t seeds[]={1u,42u,97056UL,384109UL};
    uint8_t s,hull,world,i,bits[ST_MAP_REACHABLE_BYTES],rules=1u;
    unsigned long worlds=0u;
#ifdef ST_ACHIEVEMENT_REVIEW
    rules=2u;
#endif
    for(i=0u;i<rules;i++)for(s=0u;s<sizeof(seeds)/sizeof(seeds[0]);s++){
#ifdef ST_ACHIEVEMENT_REVIEW
        assert(st_game_new_commander_scenario(&game,seeds[s],2u,4u,4u,4u,8u,20u,
            i?ST_RULE_NETWORK:ST_RULE_CLASSIC));
#else
        assert(st_game_new(&game,seeds[s],2u));
#endif
        no_gear();
        for(hull=0u;hull<ST_BUYABLE_SHIPS;hull++){
            game.ship_type=hull;game.fuel=st_game_fuel_tanks(&game);assert(game.fuel>=13u);
            for(world=0u;world<ST_SYSTEMS;world++){
                game.current=world;
                assert(st_map_reachable_set(&game,bits)>0u);
                assert(st_reachable_count(&game.galaxy,world,game.fuel)>0u);
                ++worlds;
            }
        }
        game.ship_type=1u;game.fuel=0u;
        for(world=0u;world<ST_WORMHOLES;world++){
            uint8_t forward=game.galaxy.wormholes[(world+1u)%ST_WORMHOLES];
            game.current=game.galaxy.wormholes[world];
            assert(st_is_wormhole_route(&game.galaxy,game.current,forward));
            assert(st_map_is_reachable(&game,forward));
#ifdef ST_ACHIEVEMENT_REVIEW
            {uint8_t reverse=game.galaxy.wormholes[world?world-1u:ST_WORMHOLES-1u];
             assert(st_is_wormhole_route(&game.galaxy,game.current,reverse)==i);
             if(i)assert(st_map_is_reachable(&game,reverse));}
#endif
            map("Wormhole in range","Review voyage costs");
        }
    }
    printf("PASS: %lu generated full-tank world/hull cases; exact directed/Network wormholes\n",worlds);
}
int main(void){
    test_selected_service();
    test_funding_boundaries();
    test_refill_fees();
    test_defensive_range();
    test_generated_range();
    puts("PASS: selected service reasons, sufficient local funding, refill/premium/debt limits, bounded text and no mutation");
    return 0;
}
