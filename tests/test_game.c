/* Portable core trading/travel regression tests for the current alpha. */
#include "lifetime.h"
#include "game.h"
#include "campaign.h"
#include "experiment.h"
#include "bank_rules.h"
#include "trade_screen.h"
#include "service_quote.h"
#include "cargo_quests.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame game, clean;

static void test_arrival_repairs_and_og(void){
    uint8_t i;
    uint16_t max,first,second;
    uint32_t seed;
    assert(st_game_new(&game,384109UL,2u));
    game.credits=200000UL;game.galaxy.systems[game.current].market.tech=7u;
    assert(st_game_purchase_ship(&game,4u)==ST_TRADE_OK);
    assert(st_lifetime_read(&game,ST_SHIPS_BOUGHT)==1u);
    assert(st_game_buy_equipment(&game,ST_EQUIP_SHIELD,0u)==ST_TRADE_OK);
    assert(st_game_buy_equipment(&game,ST_EQUIP_SHIELD,1u)==ST_TRADE_OK);
    max=st_game_hull_max(&game);first=st_shields[0].power;second=st_shields[1].power;
    game.hull=max-1u;game.shield_strength[0]=first-2u;game.shield_strength[1]=second-5u;
    st_game_repair_tick(&game,8u); /* Four repair points: 1 hull, 6 shield. */
    assert(game.hull==max && game.shield_strength[0]==first && game.shield_strength[1]==second-1u);
    st_game_repair_tick(&game,1u);assert(game.shield_strength[1]==second-1u);
    game.hull=max-10u;game.encounter.arrival_pending=1u;
    clean=game;
    {uint16_t n=st_random(&clean.galaxy,st_game_effective_skill(&clean,ST_SKILL_ENGINEER));
     st_game_finish_arrival(&game);
     assert(game.hull==max-10u+n && game.galaxy.rng_state==clean.galaxy.rng_state);
    }
    seed=game.galaxy.rng_state;st_game_finish_arrival(&game);assert(seed==game.galaxy.rng_state);
    game.current=70u;
    for(i=0u;i<ST_GOODS;i++){game.cargo[i]=1u;game.cost_basis[i]=50u;}
    assert(!st_game_og_reward(&game)); /* Both shield slots occupied. */
    for(i=0u;i<ST_GOODS;i++)assert(game.cargo[i]==1u && game.cost_basis[i]==50u);
    game.shield[1]=-1;game.shield_strength[1]=0u;game.cargo[0]=2u;
    assert(!st_game_og_reward(&game));
    game.cargo[0]=1u;
    assert(st_game_og_reward(&game));
    assert(game.shield[1]==2 && game.shield_strength[1]==st_shields[2].power &&
           game.cargo_quests.notice==ST_CARGO_NOTICE_OG);
    for(i=0u;i<ST_GOODS;i++)assert(!game.cargo[i] && !game.cost_basis[i]);
    assert(!st_game_og_reward(&game));
}
static void test_average_prices(void){
    uint8_t dest,i;
    STWorldMarket market;
    assert(st_game_new(&game,384109UL,2u));
    assert(st_game_visited(&game,game.current));
    for(dest=0u;dest<ST_SYSTEMS;dest++)if(dest!=game.current)break;
    assert(!st_game_visited(&game,dest));
    game.galaxy.systems[dest].market=(STWorldMarket){3u,0u,ST_STATUS_DROUGHT,4u,1u};
    market=game.galaxy.systems[dest].market;market.resource=0u;
    clean=game;
    for(i=0u;i<ST_GOODS;i++)assert(st_game_average_price(&game,dest,i)==st_standard_price(i,market));
    assert(!memcmp(&game,&clean,sizeof(game)));
    st_game_mark_visited(&game,dest);
    assert(st_game_visited(&game,dest));
    assert(st_game_average_price(&game,dest,ST_GOOD_WATER)<
           st_standard_price(ST_GOOD_WATER,market));
    market.resource=4u;
    clean=game;
    for(i=0u;i<ST_GOODS;i++)assert(st_game_average_price(&game,dest,i)==st_standard_price(i,market));
    game.galaxy.systems[dest].market.status=0u;
    for(i=0u;i<ST_GOODS;i++)assert(st_game_average_price(&game,dest,i)==st_game_average_price(&clean,dest,i));
    assert(game.galaxy.rng_state==clean.galaxy.rng_state);
    assert(!st_game_average_price(&game,ST_SYSTEMS,0u) && !st_game_average_price(&game,dest,ST_GOODS));
    assert(!st_game_visited(&game,ST_SYSTEMS));
    dest=game.galaxy.wormholes[1];
    game.current=game.galaxy.wormholes[0];game.credits=1000u;
    assert(st_game_travel(&game,dest)==ST_TRADE_OK && st_game_visited(&game,game.current));
    assert(st_lifetime_read(&game,ST_VOYAGES)==1u);
}
static void test_last_day(void){
    uint8_t offset;
    for(offset=0u;offset<=1u;offset++){
        assert(st_game_new(&game,384109UL,2u));
        game.current=game.galaxy.wormholes[0];
        game.days=UINT16_MAX-offset;
        game.experiment_status=ST_EX_FAILED-1u;
        game.experiment_offer=ST_EVENT_NO_LOCATION;
        /* Capping the recorded age must not freeze a live deadline. */
        assert(st_game_travel(&game,game.galaxy.wormholes[1])==ST_TRADE_OK);
        assert(game.days==UINT16_MAX && game.experiment_status==ST_EX_FAILED);
    }
}

static void test_warp_effects(void){
    uint8_t difficulty,day,exit;
    for(difficulty=0u;difficulty<ST_DIFFICULTIES;difficulty++){
        int16_t expected=-7;
        assert(st_game_new(&game,384109UL,difficulty));
        game.current=game.galaxy.wormholes[0];
        game.police_score=expected;
        for(day=1u;day<=9u;day++){
            if(expected< -5 && (difficulty<=2u || day%difficulty==0u))++expected;
            assert(st_game_travel(&game,game.galaxy.wormholes[day%ST_WORMHOLES])==ST_TRADE_OK);
            assert(game.police_score==expected);
        }
    }

    /* Good standing fades rather than accumulating for free. Check both
     * exact boundaries and the floor at clean on every difficulty. */
    for(difficulty=0u;difficulty<ST_DIFFICULTIES;difficulty++){
        int16_t expected=2;
        assert(st_game_new(&game,384109UL,difficulty));
        game.current=game.galaxy.wormholes[0];
        game.police_score=expected;
        for(day=1u;day<=9u;day++){
            if(expected>0 && day%3u==0u)--expected;
            assert(st_game_travel(&game,game.galaxy.wormholes[day%ST_WORMHOLES])==ST_TRADE_OK);
            assert(game.police_score==expected);
        }
    }

    assert(st_game_new(&game,384109UL,2u));
    game.galaxy.systems[game.current].market.tech=7u;
    game.credits=200000UL;
    assert(st_game_purchase_ship(&game,4u)==ST_TRADE_OK);
    assert(st_game_buy_equipment(&game,ST_EQUIP_SHIELD,0u)==ST_TRADE_OK);
    assert(st_game_buy_equipment(&game,ST_EQUIP_SHIELD,1u)==ST_TRADE_OK);
    game.current=game.galaxy.wormholes[0];
    exit=game.galaxy.wormholes[1];
    game.days=2u;
    game.police_score=1;
    game.shield_strength[0]=0u;
    game.shield_strength[1]=21u;
    game.credits=0u;
    assert(st_game_travel(&game,exit)==ST_TRAVEL_NO_FUNDS);
    assert(game.police_score==1 && game.days==2u);
    assert(!game.shield_strength[0] && game.shield_strength[1]==21u);
    game.credits=1000u;
    assert(st_game_travel(&game,exit)==ST_TRADE_OK && game.police_score==0);
    assert(game.shield_strength[0]==st_shields[0].power);
    assert(game.shield_strength[1]==st_shields[1].power);
    assert(!game.shield_strength[2]);

    game.police_score=-6;
    clean=game;
    clean.police_score=-5;
    exit=game.galaxy.wormholes[2];
    assert(st_game_travel(&game,exit)==ST_TRADE_OK && game.police_score==-5);
    assert(st_game_travel(&clean,exit)==ST_TRADE_OK);
    assert(memcmp(clean.sell_price,game.sell_price,sizeof(game.sell_price))==0);
}
static void test_market_quantity_limits(void){
    uint8_t water=ST_GOOD_WATER;
    uint16_t *stock;
    assert(st_game_new(&game,384109UL,2u));
    stock=&game.galaxy.systems[game.current].stock[water];
    game.buy_price[water]=10u;
    game.sell_price[water]=9u;
    *stock=100u;
    game.credits=1000u;
    assert(st_trade_screen_max_quantity(&game,water,0u)==15u);
    assert(!st_trade_screen_max_quantity(&game,water,1u));
    *stock=3u;
    assert(st_trade_screen_max_quantity(&game,water,0u)==3u);
    *stock=100u;
    game.credits=29u;
    assert(st_trade_screen_max_quantity(&game,water,0u)==2u);
    game.credits=9u;
    assert(!st_trade_screen_max_quantity(&game,water,0u));
    game.credits=10UL*65536UL; /* Quotient must be clamped before narrowing. */
    assert(st_trade_screen_max_quantity(&game,water,0u)==15u);
    game.cargo[water]=14u;
    assert(st_trade_screen_max_quantity(&game,water,0u)==1u);
    game.cargo[water]=15u;
    assert(!st_trade_screen_max_quantity(&game,water,0u));
    assert(st_trade_screen_max_quantity(&game,water,1u)==15u);
    game.cargo[water]=16u; /* Defensive: no unsigned underflow in free space. */
    assert(!st_trade_screen_max_quantity(&game,water,0u));
    game.cargo[water]=100u;
    assert(st_trade_screen_max_quantity(&game,water,1u)==75u);
    game.cargo[water]=1u;
    game.sell_price[water]=0u;
    assert(!st_trade_screen_max_quantity(&game,water,1u));
    game.buy_price[water]=0u;
    assert(!st_trade_screen_max_quantity(&game,water,0u));
    assert(!st_trade_screen_max_quantity(&game,ST_GOODS,0u));
    assert(!st_trade_screen_max_quantity(&game,ST_GOODS,1u));
    game.buy_price[water]=10u;
    *stock=0u;
    assert(!st_trade_screen_max_quantity(&game,water,0u));
    *stock=100u;
    clean=game;
    assert(st_trade_screen_max_quantity(&game,water,0u)==14u);
    assert(!memcmp(&game,&clean,sizeof(game)));
}
static void test_market_status(void){
    uint8_t good=ST_GOOD_WATER;
    uint16_t *stock;
    assert(st_game_new(&game,384109UL,2u));
    stock=&game.galaxy.systems[game.current].stock[good];
    game.buy_price[good]=10u;game.sell_price[good]=9u;*stock=100u;
    game.credits=1000u;
    clean=game;
    assert(st_trade_screen_status(&game,good,0u)==ST_MARKET_READY);
    assert(st_trade_screen_status(&game,good,1u)==ST_MARKET_NOT_OWNED);
    assert(!memcmp(&game,&clean,sizeof(game)));
    game.buy_price[good]=0u;
    assert(st_trade_screen_status(&game,good,0u)==ST_MARKET_NO_QUOTE);
    game.buy_price[good]=10u;*stock=0u;
    assert(st_trade_screen_status(&game,good,0u)==ST_MARKET_NO_STOCK);
    *stock=100u;game.credits=9u;
    assert(st_trade_screen_status(&game,good,0u)==ST_MARKET_NO_FUNDS);
    game.credits=1000u;game.leave_empty=15u;
    assert(st_trade_screen_status(&game,good,0u)==ST_MARKET_RESERVED);
    game.leave_empty=0u;game.cargo[good]=15u;
    assert(st_trade_screen_status(&game,good,0u)==ST_MARKET_FULL);
    game.cargo[good]=16u;
    assert(st_trade_screen_status(&game,good,0u)==ST_MARKET_FULL);
    game.debt=ST_BANK_MAX_DEBT_FOR_TRAVEL+1u;
    assert(st_trade_screen_status(&game,good,0u)==ST_MARKET_DEBT);
    assert(st_trade_screen_status(&game,good,1u)==ST_MARKET_READY);
    assert(st_trade_screen_status(&game,ST_GOODS,1u)==ST_MARKET_NO_QUOTE);
    game.cargo[good]=0u;game.debt=0u;game.services.escape_pod=game.services.insurance=1u;
    game.preferences|=ST_PREF_RESERVE;
    game.credits=st_game_next_service_cost(&game)+9u;
    assert(st_trade_screen_status(&game,good,0u)==ST_MARKET_NO_FUNDS);
}
static void test_local_event_markers(void){
    static const uint16_t expected[]={0u,(1u<<ST_GOOD_ORE)|(1u<<ST_GOOD_BLASTERS),
        1u<<ST_GOOD_MEDICINE,1u<<ST_GOOD_WATER,(1u<<ST_GOOD_GAMES)|(1u<<ST_GOOD_CRYSTALS),
        1u<<ST_GOOD_FURS,1u<<ST_GOOD_FOOD,(1u<<ST_GOOD_MACHINES)|(1u<<ST_GOOD_ROBOTS)};
    uint8_t event,good,tab;
    assert(st_game_new(&game,384109UL,2u));
    for(event=0u;event<8u;event++){
        game.galaxy.systems[game.current].market.status=event;
        for(good=0u;good<ST_GOODS;good++){
            game.buy_price[good]=1u;game.sell_price[good]=65535u;
            clean=game;
            for(tab=0u;tab<2u;tab++)
                assert(st_trade_local_event(&game,good,tab)==
                    ((expected[event]&(1u<<good))?event:0u));
            assert(!memcmp(&game,&clean,sizeof(game)));
            game.buy_price[good]=game.sell_price[good]=0u;
            assert(!st_trade_local_event(&game,good,0u) && !st_trade_local_event(&game,good,1u));
        }
    }
    assert(!st_trade_local_event(&game,ST_GOODS,0u));
}
static void test_sale_preview(void){
    uint32_t basis,proceeds;
    uint16_t n;
    const uint8_t good=ST_GOOD_WATER;
    assert(st_game_new(&game,384109UL,2u));
    game.cargo[good]=7u;game.cost_basis[good]=103u;game.sell_price[good]=21u;
    for(n=1u;n<=8u;n++){
        clean=game;
        st_trade_sale_preview(&game,good,n,game.sell_price[good],&basis,&proceeds);
        assert(!memcmp(&game,&clean,sizeof(game)));
        assert(st_game_sell(&game,good,n)==ST_TRADE_OK);
        assert(basis==clean.cost_basis[good]-game.cost_basis[good]);
        assert(proceeds==game.credits-clean.credits);
        game=clean;
    }
    game.credits=ST_MAX_CREDITS-3u;clean=game;
    st_trade_sale_preview(&game,good,7u,21u,&basis,&proceeds);
    assert(basis==103u && proceeds==3u);
    assert(st_game_sell(&game,good,7u)==ST_TRADE_OK);
    assert(proceeds==game.credits-clean.credits && !game.cost_basis[good]);
    st_trade_sale_preview(&game,good,7u,21u,&basis,&proceeds);
    assert(!basis && !proceeds);
}
static void test_smart_maintenance(void){
    STServiceQuote q;
    uint8_t i;
    assert(st_game_new(&game,384109UL,2u));
    game.current=0u;game.fuel=0u;game.hull=80u;
    game.preferences=ST_PREF_AUTO_FUEL|ST_PREF_AUTO_REPAIR;
    for(i=0u;i<ST_SYSTEMS;i++){
        game.galaxy.systems[i].x=100u;game.galaxy.systems[i].y=100u;
    }
    game.galaxy.systems[0].x=game.galaxy.systems[0].y=0u;
    game.galaxy.systems[1].x=5u;game.galaxy.systems[1].y=0u;
    for(i=0u;i<ST_WORMHOLES;i++)game.galaxy.wormholes[i]=10u+i;
    for(i=0u;i<ST_GOODS;i++){
        game.galaxy.systems[0].stock[i]=0u;game.buy_price[i]=0u;
    }
    game.buy_price[ST_GOOD_WATER]=20u;
    game.galaxy.systems[0].stock[ST_GOOD_WATER]=20u;
    /* Gnat: 8 cheap units = 160 credits, 5 fuel to exit = 10. */
    game.credits=170u;clean=game;
    st_game_auto_service_quote(&game,&q);
    assert(!memcmp(&game,&clean,sizeof(game)) && q.fuel==5u && q.fuel_cost==10u && !q.hull);
    st_game_auto_service(&game);
    assert(game.credits==160u && game.fuel==5u && game.hull==80u);
    assert(!game.career_extension[ST_SERVICE_TIP_BYTE] && game.galaxy.rng_state==clean.galaxy.rng_state);
    assert(st_game_buy(&game,ST_GOOD_WATER,8u)==ST_TRADE_OK && !game.credits);
    assert(st_game_travel(&game,1u)==ST_TRADE_OK);
    game=clean;game.credits=200u;
    st_game_auto_service_quote(&game,&q);
    assert(q.fuel==14u && q.hull==12u && q.fuel_cost+q.repair_cost==40u);
    game=clean;game.credits=9u;st_game_auto_service_quote(&game,&q);
    assert(!q.fuel && !q.hull);
    game=clean;game.preferences=ST_PREF_AUTO_REPAIR;st_game_auto_service_quote(&game,&q);
    assert(!q.fuel && !q.hull); /* Preserve cash for manual departure fuel. */
    game=clean;game.credits=1000u;st_game_auto_service_quote(&game,&q);
    assert(q.fuel==14u && q.hull==20u);
    game.debt=ST_BANK_MAX_DEBT_FOR_TRAVEL+1u;
    st_game_auto_service_quote(&game,&q);assert(!q.fuel && !q.hull);
    game=clean;game.debt=100u;game.credits=200u;
    st_game_auto_service_quote(&game,&q);
    assert(q.fuel==14u && q.hull==2u); /* Protect 10 credits interest too. */
    game=clean;game.galaxy.systems[1].x=50u;
    game.galaxy.wormholes[0]=0u;game.credits=210u;
    st_game_auto_service_quote(&game,&q);
    assert(!q.fuel && !q.hull); /* Reserve 50 cr directed wormhole tax. */
    /* Even a geometrically nearby directed exit charges the toll, never
     * a direct fuel-only trip to that same destination. */
    game.galaxy.wormholes[1]=1u;game.galaxy.systems[1].x=5u;
    st_game_auto_service_quote(&game,&q);assert(!q.fuel && !q.hull);
    game=clean;game.galaxy.systems[0].stock[ST_GOOD_WATER]=2u;
    game.buy_price[ST_GOOD_FURS]=30u;game.galaxy.systems[0].stock[ST_GOOD_FURS]=20u;
    game.credits=230u;st_game_auto_service_quote(&game,&q);
    assert(q.fuel==5u && !q.hull); /* 2*20 + 6*30 = 220 reserve. */
    game=clean;game.galaxy.systems[0].stock[ST_GOOD_WATER]=0u;
    game.credits=170u;st_game_auto_service_quote(&game,&q);
    assert(q.fuel==5u && !q.hull); /* Empty market retains next-port capital. */
    game=clean;game.services.insurance=game.services.escape_pod=1u;
    game.credits=230u;st_game_auto_service(&game);
    assert(game.fuel>=5u && game.credits>=160u+st_game_next_service_cost(&game));
}
static void test_service_tips(void){
    uint8_t i;
    assert(st_game_new(&game,384109UL,2u));
    assert(!st_service_tip_pending(&game));
    for(i=0u;i<3u;i++){
        game.credits=1000u;game.fuel=9u;game.hull=80u;
        assert(st_game_service_apply(&game,ST_SERVICE_BOTH));
        assert(st_service_tip_pending(&game)==(i==2u?ST_SERVICE_FUEL:0u));
    }
    assert(!(game.preferences&(ST_PREF_AUTO_FUEL|ST_PREF_AUTO_REPAIR)));
    clean=game;
    assert(!st_game_service_apply(&game,ST_SERVICE_BOTH));
    assert(!memcmp(&clean,&game,sizeof(game)));
    st_service_tip_answer(&game,ST_SERVICE_FUEL,0u);
    assert(st_service_tip_pending(&game)==ST_SERVICE_REPAIR);
    st_service_tip_answer(&game,ST_SERVICE_REPAIR,1u);
    assert((game.preferences&ST_PREF_AUTO_REPAIR) && !(game.preferences&ST_PREF_AUTO_FUEL));
    assert(game.credits==clean.credits && game.fuel==clean.fuel && game.hull==clean.hull);
    assert(!st_service_tip_pending(&game));
    game.fuel=9u;game.hull=80u;
    assert(st_game_service_apply(&game,ST_SERVICE_BOTH));
    assert(!st_service_tip_pending(&game));
    assert(st_game_new(&game,384109UL,2u));
    game.fuel=9u;game.hull=80u;game.credits=0u;
    assert(!st_game_service_apply(&game,ST_SERVICE_BOTH));
    assert(!game.career_extension[ST_SERVICE_TIP_BYTE]);
    game.credits=1000u;
    assert(st_game_refuel(&game,255u)==ST_TRADE_OK);
    assert(st_game_repair(&game,65535u)==ST_TRADE_OK);
    assert(!game.career_extension[ST_SERVICE_TIP_BYTE]); /* Arrival backend is uncounted. */
    st_service_tip_answer(&game,ST_SERVICE_FUEL,1u); /* Settings already discovered. */
    game.preferences&=(uint16_t)~ST_PREF_AUTO_FUEL;
    for(i=0u;i<4u;i++)st_service_tip_note_manual(&game,ST_SERVICE_FUEL);
    assert(!st_service_tip_pending(&game));
}
static void test_service_quote(void){
    STServiceQuote q;
    uint8_t mode;
    uint32_t cash;
    assert(st_game_new(&game,384109UL,2u));
    game.fuel=9u;game.hull=80u;
    for(cash=0;cash<=40u;cash++)for(mode=1u;mode<=3u;mode++){
        game.credits=cash;
        clean=game;
        st_game_service_quote(&game,mode,&q);
        assert(!memcmp(&game,&clean,sizeof(game)));
        assert(st_game_service_apply(&game,mode)==!!(q.fuel||q.hull));
        assert(game.fuel==clean.fuel+q.fuel && game.hull==clean.hull+q.hull);
        assert(game.credits+q.fuel_cost+q.repair_cost==clean.credits);
        game=clean;
        /* Compare with direct backend behavior, fuel then repair. */
        if(mode&ST_SERVICE_FUEL)(void)st_game_refuel(&game,255u);
        if(mode&ST_SERVICE_REPAIR)(void)st_game_repair(&game,65535u);
        assert(game.fuel==clean.fuel+q.fuel && game.hull==clean.hull+q.hull);
        assert(game.credits+q.fuel_cost+q.repair_cost==clean.credits);
        game=clean;
    }
}
static void test_market_debt_limit(void){
    uint8_t water=ST_GOOD_WATER;
    assert(st_game_new(&game,384109UL,2u));
    game.buy_price[water]=10u;game.sell_price[water]=9u;
    game.galaxy.systems[game.current].stock[water]=10u;
    game.credits=1000u;
    game.debt=ST_BANK_MAX_DEBT_FOR_TRAVEL;
    assert(st_trade_screen_max_quantity(&game,water,0u)==10u);
    assert(st_game_buy(&game,water,1u)==ST_TRADE_OK);
    game.debt++;
    clean=game;
    assert(!st_trade_screen_max_quantity(&game,water,0u));
    assert(st_game_buy(&game,water,1u)==ST_TRADE_DEBT);
    assert(!memcmp(&game,&clean,sizeof(game)));
    assert(st_trade_screen_max_quantity(&game,water,1u)==1u);
    assert(st_game_sell(&game,water,1u)==ST_TRADE_OK);
    assert(game.debt==ST_BANK_MAX_DEBT_FOR_TRAVEL+1u);
    assert(st_game_repay(&game,1u)==1u);
    assert(st_trade_screen_max_quantity(&game,water,0u)==9u);
    assert(st_game_buy(&game,water,1u)==ST_TRADE_OK);
}
static void test_leave_empty(void){
    uint8_t good=ST_GOOD_WATER;
    assert(st_game_new(&game,123456UL,2u));
    game.credits=100000u;game.buy_price[good]=10u;game.sell_price[good]=10u;
    game.galaxy.systems[game.current].stock[good]=50u;
    assert(!game.leave_empty && st_game_market_buy_space(&game)==15u);
    game.leave_empty=4u;
    assert(st_trade_screen_max_quantity(&game,good,0u)==11u);
    assert(st_game_buy(&game,good,99u)==ST_TRADE_OK && game.cargo[good]==11u);
    clean=game;
    assert(st_game_buy(&game,good,1u)==ST_TRADE_NO_SPACE && !memcmp(&game,&clean,sizeof(game)));
    game.leave_empty=99u;
    assert(!st_trade_screen_max_quantity(&game,good,0u));
    assert(st_trade_screen_max_quantity(&game,good,1u)==11u);
    assert(st_game_sell(&game,good,11u)==ST_TRADE_OK);
    assert(st_game_buy(&game,good,1u)==ST_TRADE_NO_SPACE);
    game.leave_empty=0u;
    assert(st_trade_screen_max_quantity(&game,good,0u)==15u);
    /* Medicine reserves cargo space independently of the market preference. */
    game.campaign.medicine=1u;game.leave_empty=3u;
    assert(st_trade_screen_max_quantity(&game,good,0u)==st_game_cargo_bays(&game)-3u);
}
static void test_flight_preferences(void){
    uint32_t fees;
    assert(st_game_new(&game,123456UL,2u));
    assert(game.preferences==ST_PREF_DEFAULT);
    game.services.escape_pod=game.services.insurance=1u;
    fees=st_game_next_service_cost(&game);
    assert(fees>0u);
    game.credits=fees+2u;
    game.preferences|=ST_PREF_RESERVE;
    assert(st_game_spendable(&game)==2u);
    game.buy_price[ST_GOOD_WATER]=3u;
    game.galaxy.systems[game.current].stock[ST_GOOD_WATER]=2u;
    assert(st_game_buy(&game,ST_GOOD_WATER,1u)==ST_TRADE_NO_FUNDS);
    assert(!st_trade_screen_max_quantity(&game,ST_GOOD_WATER,0u));
    game.preferences&=~ST_PREF_RESERVE;
    assert(st_game_spendable(&game)==fees+2u);
    assert(st_game_buy(&game,ST_GOOD_WATER,1u)==ST_TRADE_OK);
    game.encounter.active=1u;game.encounter.kind=ST_ENC_POLICE;
    assert(!st_game_should_skip_contact(&game)); /* Inspection. */
    game.encounter.session.police_pass=1u;
    assert(st_game_should_skip_contact(&game));
    game.encounter.session.hostile=1u;
    assert(!st_game_should_skip_contact(&game));
    game.encounter.session.hostile=0u;game.encounter.kind=ST_ENC_TRADER;
    game.preferences|=ST_PREF_IGNORE_TRADERS;
    assert(st_game_should_skip_contact(&game));
    game.encounter.orbit_offer=ST_ENC_ACTION_BUY;
    assert(!st_game_should_skip_contact(&game));
    game.preferences|=ST_PREF_IGNORE_ORBIT;
    assert(st_game_should_skip_contact(&game));
    game.encounter.kind=ST_ENC_CUSTOMS;
    assert(!st_game_should_skip_contact(&game));
    game.encounter.active=0u;
    game.preferences=ST_PREF_AUTO_FUEL|ST_PREF_AUTO_REPAIR;
    game.hull=1u;game.fuel=0u;game.credits=100000u;
    game.encounter.arrival_pending=1u;
    st_game_finish_arrival(&game);
    assert(game.fuel==st_game_fuel_tanks(&game) && game.hull==st_game_hull_max(&game));
    clean=game;st_game_finish_arrival(&game);
    assert(!memcmp(&clean,&game,sizeof(game)));
    game.hull=1u;game.fuel=0u;game.credits=1u;
    game.encounter.arrival_pending=1u;
    st_game_finish_arrival(&game);
    assert(game.fuel<st_game_fuel_tanks(&game) && game.hull<st_game_hull_max(&game));
}
static void test_port_disposal(void){
    uint8_t d;
    uint16_t fee,stock;
    uint32_t rng,reserve;
    for(d=0u;d<ST_DIFFICULTIES;d++){
        assert(st_game_new(&game,7654321UL,d));
        fee=(uint16_t)(5u*(d+1u));
        game.cargo[ST_GOOD_ROBOTS]=5u;game.cost_basis[ST_GOOD_ROBOTS]=500u;
        game.sell_price[ST_GOOD_ROBOTS]=0u;
        stock=game.galaxy.systems[game.current].stock[ST_GOOD_ROBOTS];
        rng=game.galaxy.rng_state;
        reserve=st_game_next_service_cost(&game);
        game.credits=reserve+fee*2u+fee-1u;
        assert(st_game_dump_limit(&game,ST_GOOD_ROBOTS)==2u);
        assert(st_game_dump(&game,ST_GOOD_ROBOTS,99u)==ST_TRADE_OK);
        assert(game.credits==reserve+fee-1u && game.cargo[ST_GOOD_ROBOTS]==3u);
        assert(game.cost_basis[ST_GOOD_ROBOTS]==300u && !game.police_score);
        assert(game.galaxy.rng_state==rng && game.galaxy.systems[game.current].stock[ST_GOOD_ROBOTS]==stock);
        clean=game;
        assert(st_game_dump(&game,ST_GOOD_ROBOTS,1u)==ST_TRADE_NO_FUNDS);
        assert(st_game_dump(&game,ST_GOODS,1u)==ST_TRADE_NONE);
        assert(st_game_dump(&game,ST_GOOD_ROBOTS,0u)==ST_TRADE_NONE);
        assert(!memcmp(&clean,&game,sizeof(game)));
    }
}
int main(void){
    uint8_t i,j,destination=ST_SYSTEMS,good=ST_GOODS;
    uint8_t oldfuel,distance=0u;
    uint16_t previous_stock,oldcargo,oldprice;
    uint32_t previous_cash;
    assert(!st_game_new(&game,1UL,ST_DIFFICULTIES));
    assert(st_game_new(&game,0x1234ABCDUL,2));
    assert(game.credits==1000UL && game.days==0);
    assert(game.fuel==14 && game.current<120 && st_game_hold(&game)==0);
    assert(st_reachable_count(&game.galaxy,game.current,14)>=3);
    assert(st_game_travel(&game,game.current)==ST_TRAVEL_INVALID);
    assert(st_game_buy(&game,ST_GOODS,1)==ST_TRADE_NONE);
    assert(st_game_buy(&game,0,0)==ST_TRADE_NONE);
    for(i=0;i<ST_GOODS;i++)
       if(game.buy_price[i]>0 && game.buy_price[i]<=game.credits &&
          game.galaxy.systems[game.current].stock[i]>0){good=i;break;}
    assert(good<ST_GOODS);
    previous_cash=game.credits;
    previous_stock=game.galaxy.systems[game.current].stock[good];
    oldprice=game.buy_price[good];
    assert(st_game_buy(&game,good,1)==ST_TRADE_OK);
    assert(game.credits==previous_cash-oldprice);
    assert(st_game_hold(&game)==1 && game.cargo[good]==1);
    assert(game.galaxy.systems[game.current].stock[good]==previous_stock-1);
    assert(st_game_sell(&game,good,1)==ST_TRADE_OK);
    assert(st_game_hold(&game)==0 && game.cargo[good]==0);
    assert(st_game_sell(&game,good,1)==ST_TRADE_NONE);
    assert(st_game_refuel(&game,1)==ST_TRADE_NONE);
    for(j=0;j<ST_SYSTEMS;j++){
       uint8_t d=st_travel_distance(&game.galaxy.systems[game.current],
                                    &game.galaxy.systems[j]);
       if(j!=game.current && d>0 && d<=game.fuel &&
          !st_is_wormhole_route(&game.galaxy,game.current,j)){
           destination=j;
           distance=d;
           break;
       }
    }
    assert(destination<ST_SYSTEMS);
    previous_cash=game.credits;
    oldfuel=game.fuel;
    assert(st_game_travel(&game,destination)==ST_TRADE_OK);
    assert(game.days==1 && game.current==destination);
    assert(game.credits==previous_cash);
    assert(game.fuel==oldfuel-distance);
    assert(game.galaxy.systems[destination].market.tech<8);
    assert(st_game_refuel(&game,1)==ST_TRADE_OK);
    assert(game.fuel==oldfuel-distance+1u);
    /* Original one-way Gnat wormhole fee is 25 * 2 = 50 credits. */
    game.current=game.galaxy.wormholes[0];
    destination=game.galaxy.wormholes[1];
    oldfuel=0;game.fuel=oldfuel;game.credits=1000;
    previous_cash=game.credits;
    assert(st_game_travel(&game,destination)==ST_TRADE_OK);
    assert(game.credits==previous_cash-ST_WORMHOLE_TAX);
    assert(game.fuel==0);
    assert(game.days==2);
    assert(!st_is_wormhole_route(&game.galaxy,destination,game.galaxy.wormholes[0]));
    game.credits=0;
    assert(st_game_refuel(&game,1)==ST_TRADE_NO_FUNDS);
    oldcargo=(uint16_t)st_game_hold(&game);
    assert(oldcargo==0);
    test_warp_effects();
    test_last_day();
    test_arrival_repairs_and_og();
    test_average_prices();
    test_market_quantity_limits();
    test_market_status();
    test_service_quote();
    test_service_tips();
    test_smart_maintenance();
    test_sale_preview();
    test_local_event_markers();
    test_market_debt_limit();
    test_port_disposal();
    test_flight_preferences();
    test_leave_empty();
    puts("PASS: trading, market quantity limits, fuel, wormhole taxes, warp police recovery and shield recharge");
    return 0;
}
