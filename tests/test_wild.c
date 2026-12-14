/* Wild's passenger requirements, tailored Zeethibal, law enforcement and save. */
#include "campaign.h"
#include "crew.h"
#include "mercenary.h"
#include "save_codec.h"
#include "news.h"
#include "recovery.h"
#include "cargo_quests.h"
#include "bank_rules.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g,backup,restored;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static void begin(void){
    assert(st_game_new_commander(&g,44199UL,2u,2u,3u,8u,7u));
    g.current=g.wild.location;
    assert(g.current<ST_SYSTEMS);
    g.credits=1000000UL;
    g.galaxy.systems[g.current].market.tech=7u;
    assert(st_game_purchase_ship(&g,4u)==ST_TRADE_OK);
    st_game_set_police_score(&g,-6);
}
static void take_wild(void){
    begin();
    assert(st_campaign_event(&g)==ST_EVENT_WILD_PICKUP);
    assert(st_game_buy_equipment(&g,ST_EQUIP_WEAPON,1u)==ST_TRADE_OK);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.wild.status==1u);
}
static void pirate(uint8_t ship){
    memset(&g.encounter,0,sizeof(g.encounter));
    g.encounter.active=1u;
    g.encounter.kind=ST_ENC_PIRATE;
    g.encounter.session.phase=ST_ENC_ACTIVE;
    g.encounter.session.hostile=1u;
    g.encounter.session.opponent.ship.ship_type=ship;
}
static void test_surrender(void){
    take_wild();pirate(ST_SHIP_GNAT);
    assert(st_shiptypes[ST_SHIP_GNAT].crew_quarters<=1u);
    assert(!st_game_surrender_loses_wild(&g));
    backup=g;
    assert(st_game_encounter_can_surrender(&g));
    assert(st_game_encounter_blackmail(&g)==25000u);
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_SURRENDER)==ST_ENC_OUTCOME_BLACKMAIL);
    assert(g.credits==backup.credits-25000u && g.wild.status==1u && g.encounter.raided);
    g=backup;
    g.cargo[ST_GOOD_WATER]=1u;
    g.cost_basis[ST_GOOD_WATER]=10u;
    assert(st_game_encounter_can_surrender(&g));
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_SURRENDER)==ST_ENC_OUTCOME_SURRENDERED);
    assert(!st_game_hold(&g) && !g.cost_basis[ST_GOOD_WATER] && g.wild.status==1u);
    take_wild();pirate(4u);
    assert(st_shiptypes[4u].crew_quarters>1u);
    assert(st_game_surrender_loses_wild(&g));
    g.encounter.session.opponent_fleeing=1u;
    assert(!st_game_encounter_can_surrender(&g));
    g.encounter.session.opponent_fleeing=0u;
    backup=g;
    assert(st_game_encounter_can_surrender(&g));
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_SURRENDER)==ST_ENC_OUTCOME_BLACKMAIL);
    assert(!g.wild.status && g.encounter.raided);
    assert(g.credits==backup.credits-25000u);
    g=backup;g.cargo[ST_GOOD_WATER]=1u;g.cost_basis[ST_GOOD_WATER]=10u;
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_SURRENDER)==ST_ENC_OUTCOME_SURRENDERED);
    assert(!g.wild.status && g.encounter.raided);
}
static void test_arrest_market(void){
    uint8_t i;
    take_wild();
    g.current=ST_EVENT_GEMULON;
    g.campaign_extra.invasion=1u;
    g.galaxy.systems[g.current].market.tech=7u;
    g.galaxy.systems[g.current].market.politics=0u;
    st_game_quotes(&g);
    g.galaxy.systems[g.current].stock[ST_GOOD_ROBOTS]=10u;
    assert(g.buy_price[ST_GOOD_ROBOTS] && g.sell_price[ST_GOOD_ROBOTS]);
    st_campaign_wild_arrest(&g);
    assert(g.campaign_extra.invasion==ST_INVASION_FAILED);
    assert(!g.galaxy.systems[g.current].market.tech && !g.galaxy.systems[g.current].market.politics);
    for(i=0u;i<ST_GOODS;i++){
        if(st_goods[i].tech_production>0u)assert(!g.buy_price[i]);
        if(st_goods[i].tech_usage>0u)assert(!g.sell_price[i]);
    }
    assert(st_game_buy(&g,ST_GOOD_ROBOTS,1u)==ST_TRADE_NONE);
    assert(!g.cargo[ST_GOOD_ROBOTS]);
    /* Imprisonment elsewhere must not reroll a still-valid market. */
    take_wild();g.campaign_extra.invasion=1u;
    assert(g.current!=ST_EVENT_GEMULON);
    backup=g;st_campaign_wild_arrest(&g);
    assert(g.port_news&ST_PORT_NEWS_BIT(ST_PORT_WILD_ARREST));
    assert(g.campaign_extra.invasion==ST_INVASION_FAILED);
    assert(g.galaxy.rng_state==backup.galaxy.rng_state);
}
static void test_arrest_edges(void){
    uint32_t credits;
    uint8_t i;
    STBank expected={0};
    /* Forced sale uses the insured hull valuation, plus remaining legal cargo. */
    assert(st_game_new(&g,44199UL,2u));
    g.credits=0u;st_game_set_police_score(&g,-6);
    st_tribbles_set(&g,50u);
    g.cargo[ST_GOOD_WATER]=2u;g.cost_basis[ST_GOOD_WATER]=64u;
    assert(st_game_ship_tradein(&g)==4064L && st_game_ship_without_cargo(&g,1u)==9000L);
    st_campaign_wild_arrest(&g);
    assert(g.ship_type==0u && g.credits==8564u && !st_tribbles(&g) && !st_game_hold(&g));
    /* Confiscated contraband cannot create phantom forced-sale proceeds.
     * 4064 + 3000 net worth still yields the same 500-credit fine at -6. */
    assert(st_game_new(&g,44199UL,2u));
    g.credits=0u;st_game_set_police_score(&g,-6);
    st_tribbles_set(&g,50u);
    g.cargo[ST_GOOD_WATER]=2u;g.cost_basis[ST_GOOD_WATER]=64u;
    g.cargo[ST_GOOD_BLASTERS]=1u;g.cost_basis[ST_GOOD_BLASTERS]=1000u;
    g.cargo[ST_GOOD_CRYSTALS]=1u;g.cost_basis[ST_GOOD_CRYSTALS]=2000u;
    assert(st_game_ship_tradein(&g)==7064L);
    st_campaign_wild_arrest(&g);
    assert(g.ship_type==0u && g.credits==8564u && !st_game_hold(&g));
    assert(!g.cost_basis[ST_GOOD_BLASTERS] && !g.cost_basis[ST_GOOD_CRYSTALS]);
    /* A positive police record cannot turn Wild's fine into a reward. */
    take_wild();st_game_set_police_score(&g,20);credits=g.credits;
    st_campaign_wild_arrest(&g);
    assert(g.credits==credits-525u && !g.wild.status);
    /* Negative net worth cannot turn the fine into a credit against debt. */
    assert(st_game_new(&g,44199UL,2u));
    g.credits=500u;g.debt=100000UL;st_game_set_police_score(&g,-6);
    expected.debt=g.debt;
    for(i=0u;i<30u;i++)(void)st_bank_interest(&expected);
    st_campaign_wild_arrest(&g);
    assert(!g.credits && g.debt==expected.debt && g.ship_type==ST_SHIP_GNAT);
    /* Arrest skips normal Travel() arrival processing, as in Palm. */
    take_wild();g.preferences|=ST_PREF_AUTO_FUEL|ST_PREF_AUTO_REPAIR;
    g.fuel=1u;g.hull=60u;g.encounter.active=1u;
    g.encounter.arrival_pending=1u;g.cargo_quests.arrival_pending=1u;
    st_tribbles_set(&g,50u);g.cargo[ST_GOOD_WATER]=2u;g.cost_basis[ST_GOOD_WATER]=64u;
    st_campaign_wild_arrest(&g);
    assert(!g.encounter.active && !g.encounter.arrival_pending && !g.cargo_quests.arrival_pending);
    assert(g.hull==60u && g.fuel==1u && st_tribbles(&g)==50u && g.cargo[ST_GOOD_WATER]==2u);
}
int main(void){
    uint8_t i,world;
    uint16_t bribe;
    uint32_t credits,expected;
    int32_t net;
    assert(st_game_new(&g,44199UL,2u));
    assert(st_campaign_wild_valid(&g));
    g.current=g.wild.location;
    assert(st_campaign_event(&g)==ST_EVENT_NONE);
    st_game_set_police_score(&g,-6);
    backup=g;
    assert(st_campaign_pickup_status(&g,ST_EVENT_WILD_PICKUP)==ST_TRADE_NO_SLOT);
    assert(!memcmp(&g,&backup,sizeof(g)));
    assert(st_campaign_accept(&g)==ST_TRADE_NO_SLOT && !memcmp(&g,&backup,sizeof(g)));
    begin();backup=g;
    assert(st_campaign_pickup_status(&g,ST_EVENT_WILD_PICKUP)==ST_TRADE_UNAVAILABLE);
    assert(!memcmp(&g,&backup,sizeof(g)));
    assert(st_campaign_accept(&g)==ST_TRADE_UNAVAILABLE && !memcmp(&g,&backup,sizeof(g)));
    assert(st_game_buy_equipment(&g,ST_EQUIP_WEAPON,1u)==ST_TRADE_OK);
    backup=g;
    assert(st_campaign_pickup_status(&g,ST_EVENT_WILD_PICKUP)==ST_TRADE_OK);
    assert(!memcmp(&g,&backup,sizeof(g)));
    g.cargo_quests.reactor=1u;backup=g;
    assert(st_campaign_pickup_status(&g,ST_EVENT_WILD_PICKUP)==ST_TRADE_UNAVAILABLE);
    assert(st_campaign_accept(&g)==ST_TRADE_UNAVAILABLE && !memcmp(&g,&backup,sizeof(g)));
    g.campaign_extra.jarek=1u;backup=g;
    assert(st_campaign_pickup_status(&g,ST_EVENT_WILD_PICKUP)==ST_TRADE_NO_SLOT);
    assert(st_campaign_accept(&g)==ST_TRADE_NO_SLOT && !memcmp(&g,&backup,sizeof(g)));
    take_wild();
    assert(st_crew_occupied_berths(&g)==1u);
    assert(st_game_purchase_ship(&g,ST_SHIP_GNAT)==ST_TRADE_NO_SLOT);
    assert(st_game_sell_equipment(&g,ST_EQUIP_WEAPON,0u)==ST_TRADE_OK);
    for(world=0u;world<ST_SYSTEMS;world++)if(world!=g.current)break;
    backup=g;
    assert(st_game_travel(&g,world)==ST_TRAVEL_WILD_UNARMED && !memcmp(&g,&backup,sizeof(g)));
    /* Wild refuses departure, not unrelated local events. */
    assert(st_campaign_event(&g)!=ST_EVENT_WILD_LEAVE);
    g.current=ST_EVENT_JAPORI;g.campaign.medicine=1u;
    assert(st_campaign_event(&g)==ST_EVENT_MEDICINE_DELIVERY);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.campaign.medicine==2u);
    assert(g.wild.status==1u && !st_campaign_wild_armed(&g));

    /* Confirm inline dismissal only as part of a successful voyage. */
    g=backup;
    for(world=0u;world<ST_SYSTEMS;world++)if(world!=g.current &&
        (st_is_wormhole_route(&g.galaxy,g.current,world) ||
         st_travel_distance(&g.galaxy.systems[g.current],&g.galaxy.systems[world])<=g.fuel))break;
    assert(world<ST_SYSTEMS);
    g.debt=100001UL;restored=g;
    assert(st_game_travel_dismiss_wild(&g,world,0u)==ST_TRAVEL_DEBT_LIMIT && !memcmp(&g,&restored,sizeof(g)));
    g=backup;g.credits=1000000UL;
    restored=g;restored.wild.status=0u;
    assert(st_game_travel(&restored,world)==ST_TRADE_OK);
    assert(st_game_travel_dismiss_wild(&g,world,0u)==ST_TRADE_OK);
    assert(!memcmp(&g,&restored,sizeof(g)));

    take_wild();st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&restored,ram) && restored.wild.status==1u);
    g.current=ST_EVENT_KRAVAT;
    assert(st_campaign_event(&g)==ST_EVENT_WILD_DELIVERY);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.wild.status==2u && g.police_score==0);
    assert(g.port_news&ST_PORT_NEWS_BIT(ST_PORT_WILD));
    assert(st_mercenary_offer(&g)==ST_MERC_ZEETHIBAL);
    assert(st_mercenary_skill(&g,ST_MERC_ZEETHIBAL,ST_SKILL_PILOT)==10u);
    assert(st_mercenary_skill(&g,ST_MERC_ZEETHIBAL,ST_SKILL_FIGHTER)==8u);
    assert(st_mercenary_wage(&g,ST_MERC_ZEETHIBAL)==0u);
    assert(st_mercenary_hire(&g,ST_MERC_ZEETHIBAL)==ST_TRADE_OK);
    assert(st_game_effective_skill(&g,ST_SKILL_PILOT)==10u && st_crew_wages(&g)==0u);
    assert(st_campaign_wild_valid(&g) && st_crew_valid(&g));
    st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&restored,ram) && restored.wild.status==2u &&
           restored.mercenaries.aboard[0]==ST_MERC_ZEETHIBAL && !st_crew_wages(&restored));
    ram[ST_SAVE_FIELD_OFFSET(1u,wild)]^=1u;
    assert(st_save_load_slots(&restored,ram) && restored.wild.status==1u);

    take_wild();
    /* An ordinary neutral patrol detects the passenger even with no cargo. */
    for(i=0;i<ST_POLITICS;i++)if(st_politics[i].bribe)break;
    assert(i<ST_POLITICS);
    g.galaxy.systems[g.current].market.politics=i;
    g.encounter.active=1u;g.encounter.kind=ST_ENC_POLICE;
    g.encounter.session.hostile=0u;g.encounter.ticks_left=0u;
    net=st_game_ship_tradein(&g)+(int32_t)g.credits;
    expected=((uint32_t)net/(20UL*st_politics[i].bribe)+99UL)/100UL*200UL;
    if(expected<100UL)expected=100UL;
    if(expected>10000UL)expected=10000UL;
    bribe=st_game_encounter_bribe(&g);
    assert(bribe==expected);
    credits=g.credits;
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_BRIBE)==ST_ENC_OUTCOME_BRIBED);
    assert(g.wild.status==1u && g.credits==credits-bribe);
    g.encounter.active=1u;g.encounter.kind=ST_ENC_POLICE;
    g.encounter.session.hostile=0u;
    credits=g.credits;
    net=st_game_ship_tradein(&g)+(int32_t)credits;
    expected=(1UL+(((uint32_t)net*6UL/100UL)/500UL))*500UL;
    expected+=expected/20UL;
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_INSPECT)==ST_ENC_OUTCOME_ARRESTED);
    assert(!g.wild.status && !g.encounter.active && g.days==30u && g.police_score==-5);
    assert(g.credits==credits-expected);
    take_wild();g.services.escape_pod=1u;g.hull=0u;
    assert(st_recovery_on_loss(&g) && !g.wild.status && g.police_score==-10);
    test_surrender();
    test_arrest_market();
    test_arrest_edges();
    puts("PASS: Wild transport, berth/weapon gates, original Zeethibal skills, patrol bribe and arrest, surrender and invasion market, save/recovery");
    return 0;
}
