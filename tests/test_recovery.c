/* Escape pod purchase, insurance charges, and combat recovery across saves. */
#include "recovery.h"
#include "campaign.h"
#include "crew.h"
#include "save_codec.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static STGame game,restored;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];

static void test_pod_eligibility(void){
    uint8_t reserve,shortfall,status;
    uint32_t fees;
    for(reserve=0u;reserve<2u;reserve++)for(shortfall=0u;shortfall<2u;shortfall++){
        assert(st_game_new(&game,313177u,2u));
        game.credits=200000UL;game.galaxy.systems[game.current].market.tech=7u;
        assert(st_game_purchase_ship(&game,4u)==ST_TRADE_OK);
        game.services.crew_roles=1u<<ST_SKILL_PILOT;
        game.preferences=reserve?ST_PREF_RESERVE:0u;
        fees=st_game_next_service_cost(&game);assert(fees>0u);
        game.credits=ST_ESCAPE_POD_COST+(reserve?fees:0u)-shortfall;
        assert(st_game_spendable(&game)==ST_ESCAPE_POD_COST-shortfall);
        restored=game;status=shortfall?ST_TRADE_NO_FUNDS:ST_TRADE_OK;
        assert(st_recovery_pod_status(&game)==status && !memcmp(&game,&restored,sizeof(game)));
        assert(st_recovery_buy_pod(&game)==status);
        if(shortfall)assert(!memcmp(&game,&restored,sizeof(game)));
        else assert(game.services.escape_pod && game.credits==restored.credits-ST_ESCAPE_POD_COST);
    }
    game=restored;game.credits=100000UL;
    game.galaxy.systems[game.current].market.tech=st_shiptypes[0].min_tech-1u;
    restored=game;
    assert(st_recovery_pod_status(&game)==ST_TRADE_UNAVAILABLE);
    assert(st_recovery_buy_pod(&game)==ST_TRADE_UNAVAILABLE && !memcmp(&game,&restored,sizeof(game)));
    game.galaxy.systems[game.current].market.tech=7u;
    game.encounter.active=1u;assert(st_recovery_pod_status(&game)==ST_TRADE_UNAVAILABLE);
    game.encounter.active=0u;game.game_over=1u;assert(st_recovery_pod_status(&game)==ST_TRADE_UNAVAILABLE);
    game.game_over=0u;game.services.escape_pod=1u;assert(st_recovery_pod_status(&game)==ST_TRADE_UNAVAILABLE);
}

static uint8_t adjacent_world(void){
    uint8_t i;
    for(i=0u;i<ST_SYSTEMS;i++){
        if(i!=game.current && !st_is_wormhole_route(&game.galaxy,game.current,i) &&
            st_travel_distance(&game.galaxy.systems[game.current],&game.galaxy.systems[i])<=game.fuel)
            return i;
    }
    return game.current;
}

static void test_coverage_and_warp(void){
    uint8_t destination,origin,fuel;
    uint32_t premium;
    assert(st_game_new(&game,313177u,2u));
    game.galaxy.systems[game.current].market.tech=st_shiptypes[0].min_tech;
    assert(st_recovery_buy_pod(&game)==ST_TRADE_NO_FUNDS);
    assert(game.credits==1000u && !game.services.escape_pod);
    assert(st_recovery_toggle_insurance(&game)==ST_TRADE_UNAVAILABLE);
    assert(!st_recovery_premium(&game));

    game.credits=3000u;
    game.galaxy.systems[game.current].market.tech=st_shiptypes[0].min_tech-1u;
    assert(st_recovery_buy_pod(&game)==ST_TRADE_UNAVAILABLE);
    assert(game.credits==3000u && !game.services.escape_pod);
    game.galaxy.systems[game.current].market.tech=st_shiptypes[0].min_tech;
    assert(st_recovery_buy_pod(&game)==ST_TRADE_OK);
    assert(game.credits==3000u-ST_ESCAPE_POD_COST);
    assert(st_recovery_buy_pod(&game)==ST_TRADE_UNAVAILABLE);
    assert(st_recovery_toggle_insurance(&game)==ST_TRADE_OK);
    premium=st_recovery_premium(&game);
    assert(premium==22u); /* 3/4 of Gnat + 3/4 of Pulse laser, no cargo. */

    destination=adjacent_world();
    origin=game.current;
    fuel=game.fuel;
    assert(destination!=origin);
    game.credits=premium-1u;
    assert(st_game_travel(&game,destination)==ST_TRAVEL_NO_FUNDS);
    assert(game.current==origin && game.fuel==fuel && game.credits==premium-1u);
    assert(!game.services.no_claim && !game.services.fees_paid);
    game.credits=premium;
    assert(st_game_travel(&game,destination)==ST_TRADE_OK);
    assert(!game.credits && game.services.no_claim==1u && game.services.fees_paid==premium);
    assert(st_recovery_premium(&game)<premium);

    st_save_store_slots(ram,&game);
    assert(st_save_load_slots(&restored,ram));
    assert(restored.services.escape_pod && restored.services.insurance);
    assert(restored.services.no_claim==1u && restored.services.fees_paid==premium);
    assert(st_recovery_premium(&restored)==st_recovery_premium(&game));
    game.encounter.active=0u;
    assert(st_recovery_toggle_insurance(&game)==ST_TRADE_OK);
    assert(game.services.escape_pod && !game.services.insurance && !game.services.no_claim);
}

static void test_replacement_hulls(void){
    assert(st_game_new(&game,8425u,3u));
    game.services.escape_pod=1u;
    game.ship_type=0u;
    assert(!st_recovery_on_loss(&game)); /* An intact hull cannot trigger rescue. */
    game.hull=0;
    assert(st_recovery_on_loss(&game));
    assert(game.ship_type==0u);
    assert(game.hull==st_shiptypes[0].hull_strength);
    assert(!game.services.escape_pod);
    game.hull=0u;
    assert(!st_recovery_on_loss(&game)); /* The cartridge consumed the only pod. */

    game.ship_type=3u;
    game.services.escape_pod=1u;
    assert(st_recovery_on_loss(&game));
    assert(game.ship_type==0u && game.credits==0u && game.days==6u);
    game.hull=0u;game.credits=123u;game.services.escape_pod=1u;
    assert(st_recovery_on_loss(&game));
    assert(game.credits==0u && game.debt==377u && game.days==9u);
}

static void test_live_recovery(void){
    STEncounterSession *battle;
    uint8_t i,result=ST_ENC_OUTCOME_STILL_FIGHTING,origin;
    assert(st_game_new(&game,784456u,4u));
    game.ship_type=2u;
    game.hull=1u;
    game.fuel=1u;
    game.services.escape_pod=1u;
    game.services.insurance=1u;
    game.services.no_claim=17u;
    game.services.fees_paid=300u;
    game.credits=213u;
    game.debt=222u;
    game.cargo[0]=1u;
    game.cost_basis[0]=23u;
    game.gadget[0]=ST_GADGET_EXTRA_BAYS;
    game.encounter.active=1u;
    game.encounter.kind=ST_ENC_PIRATE;
    game.encounter.ticks_left=10u;
    battle=&game.encounter.session;
    battle->phase=ST_ENC_ACTIVE;
    battle->hostile=1u;
    battle->difficulty=4u;
    battle->opponent.kind=ST_ENC_PIRATE;
    battle->opponent.ship.max_hull=500u;
    battle->opponent.ship.hull=500u;
    battle->opponent.ship.fighter=12u;
    battle->opponent.ship.pilot=12u;
    battle->opponent.ship.engineer=12u;
    battle->opponent.ship.ship_size=2u;
    memset(battle->opponent.ship.weapon,-1,sizeof(battle->opponent.ship.weapon));
    memset(battle->opponent.ship.shield,-1,sizeof(battle->opponent.ship.shield));
    battle->opponent.ship.weapon[0]=ST_WEAPONS-1u;
    battle->player=battle->opponent.ship;
    battle->player.ship_type=game.ship_type;
    battle->player.hull=game.hull;
    battle->player.max_hull=st_shiptypes[game.ship_type].hull_strength;
    battle->player.weapon[0]=0;
    battle->player.fighter=1u;
    battle->player.pilot=1u;
    battle->player.engineer=1u;
    origin=game.current;

    for(i=0u;i<10u && result==ST_ENC_OUTCOME_STILL_FIGHTING;i++)
        result=st_game_encounter_action(&game,ST_ENC_ACTION_ATTACK);
    assert(result==ST_ENC_OUTCOME_RESCUED);
    assert(!game.game_over && !game.encounter.active && !game.encounter.ticks_left);
    assert(game.ship_type==0u && game.current==origin && game.days==3u);
    assert(game.hull==st_shiptypes[0].hull_strength && game.fuel==st_shiptypes[0].fuel_tanks);
    assert(!game.services.insurance && !game.services.escape_pod && !game.services.no_claim);
    /* Firefly 18750 + pulse 1500 + bays 1875 - hull 100 - fuel 48. */
    assert(game.services.fees_paid==300u && game.credits==21690u && game.debt==222u);
    assert(!st_game_hold(&game) && !game.cost_basis[0]);
    assert(game.weapon[0]<0 && game.gadget[0]<0 && game.shield[0]<0);
    st_save_store_slots(ram,&game);
    assert(st_save_load_slots(&restored,ram));
    assert(!restored.game_over && !restored.encounter.active);
    assert(restored.ship_type==0u && restored.hull==game.hull && restored.days==3u);
    assert(!restored.services.insurance && !restored.services.escape_pod);
}

/* A rescue costs three days. If those days finish the invasion at the
 * current port, quotes for the old high-tech market must not survive. */
static void test_rescue_during_invasion(void){
    uint32_t seed,rng;
    uint8_t i;
    STGame before;
    for(seed=90100u;seed<90300u;seed++){
        assert(st_game_new(&game,seed,2u));
        if(game.campaign_extra.invasion_location>=ST_SYSTEMS ||
           game.galaxy.systems[ST_EVENT_GEMULON].market.tech<7u)continue;
        game.current=game.campaign_extra.invasion_location;
        st_game_mark_visited(&game,game.current);
        st_game_quotes(&game);
        assert(st_campaign_accept(&game)==ST_TRADE_OK);
        for(i=0u;i<4u;i++)st_campaign_advance(&game);
        game.days=4u;
        game.current=ST_EVENT_GEMULON;
        st_game_mark_visited(&game,game.current);
        st_game_quotes(&game);
        if(game.buy_price[ST_GOOD_ROBOTS] && game.galaxy.systems[game.current].stock[ST_GOOD_ROBOTS])break;
    }
    assert(seed<90300u && game.campaign_extra.invasion==5u);
    game.credits=10000u;
    assert(st_recovery_buy_pod(&game)==ST_TRADE_OK);
    game.hull=0u;
    before=game;
    assert(st_recovery_on_loss(&game));
    assert(game.current==ST_EVENT_GEMULON && game.days==7u);
    assert(game.campaign_extra.invasion==ST_INVASION_FAILED);
    assert(!game.galaxy.systems[game.current].market.tech &&
           !game.galaxy.systems[game.current].market.politics);
    for(i=0u;i<ST_GOODS;i++){
        if(st_goods[i].tech_production>0u)assert(!game.buy_price[i]);
        if(st_goods[i].tech_usage>0u)assert(!game.sell_price[i]);
    }
    assert(st_game_buy(&game,ST_GOOD_ROBOTS,1u)==ST_TRADE_NONE);
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&game);
    assert(st_save_load_slots(&restored,ram) && !restored.buy_price[ST_GOOD_ROBOTS] &&
        !restored.sell_price[ST_GOOD_ROBOTS]);

    /* If Gemulon falls while rescued elsewhere, the local price/RNG stream
     * must not reroll. */
    game=before;game.current=ST_EVENT_JAPORI;
    st_game_mark_visited(&game,game.current);st_game_quotes(&game);
    before=game;rng=game.galaxy.rng_state;
    assert(st_recovery_on_loss(&game) && game.campaign_extra.invasion==ST_INVASION_FAILED);
    assert(game.galaxy.rng_state==rng);
    assert(!memcmp(game.buy_price,before.buy_price,sizeof(game.buy_price)) &&
           !memcmp(game.sell_price,before.sell_price,sizeof(game.sell_price)));
}

int main(void){
    test_pod_eligibility();
    test_coverage_and_warp();
    test_replacement_hulls();
    test_live_recovery();
    test_rescue_during_invasion();
    puts("PASS: ship coverage, warp premium, single-use rescue and cartridge save recovery");
    return 0;
}
