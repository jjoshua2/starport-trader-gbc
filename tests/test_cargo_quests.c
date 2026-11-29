/* Verify special cargo rules, once-per-arrival effects and save trailers. */
#include "campaign.h"
#include "cargo_quests.h"
#include "boss_quests.h"
#include "career.h"
#include "save_codec.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static STGame g,old,loaded;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static void start(void){
    uint32_t seed;
    for(seed=1;seed<=256u;seed++){
        assert(st_game_new(&g,seed,2u));
        assert(st_cargo_quests_valid(&g));
        if(g.cargo_quests.locations[ST_REACTOR_OFFER]<ST_SYSTEMS)break;
    }
    assert(seed<=256u);
    g.credits=1000000UL;
}
static void pickup_reactor(void){
    g.current=g.cargo_quests.locations[ST_REACTOR_OFFER];
    assert(st_campaign_event(&g)==ST_EVENT_NONE);
    g.police_score=-6;g.reputation=40u;
    assert(st_campaign_event(&g)==ST_EVENT_REACTOR_PICKUP);
    assert(st_campaign_accept(&g)==ST_TRADE_OK);
}
static uint16_t crc(uint16_t c,const uint8_t *data,size_t n){
    while(n--){
        uint8_t i;c^=(uint16_t)*data++<<8;
        for(i=0;i<8u;i++)c=(uint16_t)((c<<1)^((c&0x8000u)?0x1021u:0u));
    }
    return c;
}
static void downgrade(uint8_t version){
    uint16_t check;
    ram[4]=version;
    check=crc(0xffffu,ram+4u,8u);
    check=crc(check,ram+ST_SAVE_HEADER_BYTES,ST_SAVE_CORE_BYTES);
    ram[12]=(uint8_t)check;ram[13]=(uint8_t)(check>>8);
    check=crc(0xffffu,ram+2u*ST_SAVE_SLOT_BYTES,ST_SAVE_SCORE_BYTES);
    check=crc(check,ram+ST_SAVE_SERVICES_OFFSET,ST_SAVE_SERVICE_BYTES);
    check=crc(check,ram+ST_SAVE_CAMPAIGN_OFFSET,ST_SAVE_CAMPAIGN_BYTES);
    check=crc(check,ram+ST_SAVE_NEWS_OFFSET,1u);
    check=crc(check,ram+ST_SAVE_QUEST_EXTRA_OFFSET,ST_SAVE_QUEST_EXTRA_BYTES);
    check=crc(check,ram+ST_SAVE_MERC_OFFSET,ST_SAVE_MERC_BYTES);
    if(version>=ST_SAVE_WILD_VERSION)check=crc(check,ram+ST_SAVE_WILD_OFFSET,ST_SAVE_WILD_BYTES);
    if(version>=ST_SAVE_CARGO_QUEST_VERSION)check=crc(check,ram+ST_SAVE_CARGO_QUEST_OFFSET,ST_SAVE_CARGO_QUEST_BYTES);
    if(version>=ST_SAVE_QUOTE_BITS_VERSION)check=crc(check,ram+ST_SAVE_QUOTE_BITS_OFFSET,ST_SAVE_QUOTE_BITS_BYTES);
    if(version>=ST_SAVE_LOTTERY_VERSION)check=crc(check,ram+ST_SAVE_LOTTERY_OFFSET,1u);
    if(version>=ST_SAVE_BOSS_VERSION)check=crc(check,ram+ST_SAVE_BOSS_OFFSET,ST_SAVE_BOSS_BYTES);
    ram[14]=(uint8_t)check;ram[15]=(uint8_t)(check>>8);
}
static void test_quote_save(void){
    uint8_t i;
    uint32_t rng;
    start();
    for(i=0u;i<ST_GOODS;i++)g.sell_price[i]=(uint16_t)(101u+i);
    st_game_set_police_score(&g,-6);
    assert(g.criminal_quote_bits==1u);
    rng=g.galaxy.rng_state;
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram));
    assert(loaded.criminal_quote_bits==1u && loaded.galaxy.rng_state==rng);
    st_game_set_police_score(&loaded,0);
    for(i=0u;i<ST_GOODS;i++)assert(loaded.sell_price[i]==101u+i);
    assert(loaded.galaxy.rng_state==rng);
    st_save_store_slots(ram,&loaded);
    ram[ST_SAVE_QUOTE_BITS_OFFSET+ST_SAVE_QUOTE_BITS_BYTES]^=1u;
    assert(st_save_load_slots(&loaded,ram) && loaded.criminal_quote_bits==1u);
    /* v14 includes quote bits but not the starting-port prize. */
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    downgrade(ST_SAVE_QUOTE_BITS_VERSION);
    ram[ST_SAVE_LOTTERY_OFFSET]=g.current;
    assert(st_save_load_slots(&loaded,ram));
    assert(loaded.criminal_quote_bits==1u && loaded.lottery_location==ST_EVENT_NO_LOCATION);
    /* A v15 profile must retain its lottery and quote bits, while boss
     * placement ignores arbitrary bytes beyond that format's last trailer. */
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);downgrade(ST_SAVE_LOTTERY_VERSION);
    memset(ram+ST_SAVE_BOSS_OFFSET,255u,2u*ST_SAVE_BOSS_BYTES);
    assert(st_save_load_slots(&loaded,ram) && st_boss_valid(&loaded));
    assert(loaded.lottery_location==g.lottery_location && loaded.criminal_quote_bits==g.criminal_quote_bits);
    assert(!loaded.monster_status && !loaded.dragonfly_status && loaded.galaxy.rng_state==rng);
    /* v16 must keep both older boss quests intact. */
    g.monster_offer=ST_EVENT_NO_LOCATION;g.monster_status=1u;
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);downgrade(ST_SAVE_BOSS_VERSION);
    memset(ram+ST_SAVE_SCARAB_OFFSET,255u,2u*ST_SAVE_SCARAB_BYTES);
    assert(st_save_load_slots(&loaded,ram) && st_scarab_valid(&loaded));
    assert(loaded.monster_status==1u && loaded.dragonfly_offer==g.dragonfly_offer && !loaded.scarab_status);
    assert(loaded.galaxy.rng_state==rng);
    /* Legacy v13 saved only the discounted quote. Its original ambiguity
     * cannot be recovered; select the lower compatible price, no reroll. */
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    downgrade(ST_SAVE_CARGO_QUEST_VERSION);
    memset(ram+ST_SAVE_QUOTE_BITS_OFFSET,255u,2u*ST_SAVE_QUOTE_BITS_BYTES);
    assert(st_save_load_slots(&loaded,ram) && !loaded.criminal_quote_bits);
    assert(!memcmp(loaded.sell_price,g.sell_price,sizeof(g.sell_price)));
    st_game_set_police_score(&loaded,0);
    assert(loaded.sell_price[0]==100u && loaded.galaxy.rng_state==rng);
}
int main(void){
    unsigned i;
    uint32_t credits,pop;
    int32_t worth;
    uint8_t dest;
    test_quote_save();
    start();
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);downgrade(ST_SAVE_MERC_VERSION);
    memset(ram+ST_SAVE_CARGO_QUEST_OFFSET,255u,2u*ST_SAVE_CARGO_QUEST_BYTES);
    assert(st_save_load_slots(&loaded,ram) && st_cargo_quests_valid(&loaded));
    assert(!memcmp(&g.cargo_quests,&loaded.cargo_quests,sizeof(g.cargo_quests)));
    g.current=g.cargo_quests.locations[ST_TRIBBLE_OFFER];
    worth=st_game_ship_tradein(&g);
    g.credits=999u;old=g;
    assert(st_campaign_accept(&g)==ST_TRADE_NO_FUNDS && !memcmp(&g,&old,sizeof(g)));
    g.credits=1000u;
    assert(st_campaign_event(&g)==ST_EVENT_TRIBBLE_BUY);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.credits==0u && st_tribbles(&g)==1u);
    assert(st_game_ship_tradein(&g)==worth-(int32_t)st_shiptypes[g.ship_type].price/2);
    st_cargo_quests_depart(&g);st_cargo_quests_arrive(&g);
    assert(st_tribbles(&g)==2u);
    old=g;st_cargo_quests_arrive(&g);assert(!memcmp(&g,&old,sizeof(g)));
    g.cargo[ST_GOOD_FOOD]=4u;g.cost_basis[ST_GOOD_FOOD]=400u;
    st_cargo_quests_depart(&g);st_cargo_quests_arrive(&g);
    assert(st_tribbles(&g)>100u && g.cargo[ST_GOOD_FOOD]<4u);
    assert(g.cost_basis[ST_GOOD_FOOD]==100UL*g.cargo[ST_GOOD_FOOD]);
    g.cargo[ST_GOOD_CRYSTALS]=3u;g.cost_basis[ST_GOOD_CRYSTALS]=3000u;
    st_cargo_quests_depart(&g);st_cargo_quests_arrive(&g);
    assert(st_tribbles(&g)<=5u && g.cargo[ST_GOOD_CRYSTALS]<3u);
    assert(g.cargo[ST_GOOD_FURS]+g.cargo[ST_GOOD_CRYSTALS]==3u);
    assert(g.cost_basis[ST_GOOD_CRYSTALS]==1000UL*g.cargo[ST_GOOD_CRYSTALS]);
    st_tribbles_set(&g,ST_TRIBBLE_MAX);
    g.current=g.cargo_quests.locations[ST_TRIBBLE_FIRST_BUYER];
    assert(st_campaign_event(&g)==ST_EVENT_TRIBBLE_SELL);
    credits=g.credits;
    assert(st_campaign_accept(&g)==ST_TRADE_OK && !st_tribbles(&g) && g.credits==credits+50000UL);
    assert(st_campaign_event(&g)==ST_EVENT_NONE);

    start();g.current=g.cargo_quests.locations[ST_REACTOR_OFFER];
    g.police_score=-6;g.reputation=39u;assert(st_campaign_event(&g)==ST_EVENT_NONE);
    g.reputation=40u;g.cargo[0]=1u;old=g;
    assert(st_campaign_accept(&g)==ST_TRADE_NO_SPACE && !memcmp(&g,&old,sizeof(g)));
    g.cargo[0]=0u;
    assert(st_campaign_accept(&g)==ST_TRADE_OK && st_game_cargo_bays(&g)==0u);
    assert(st_game_purchase_ship(&g,4u)==ST_TRADE_UNAVAILABLE);
    st_cargo_quests_depart(&g);st_cargo_quests_arrive(&g);
    assert(g.cargo_quests.reactor==2u && st_reactor_bays(&g)==15u);
    st_cargo_quests_depart(&g);st_cargo_quests_arrive(&g);
    assert(st_reactor_bays(&g)==14u && st_game_cargo_bays(&g)==1u);
    st_tribbles_set(&g,8u);st_cargo_quests_depart(&g);st_cargo_quests_arrive(&g);
    assert(!st_tribbles(&g));
    memset(ram,0,sizeof(ram));
    st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram) && loaded.cargo_quests.reactor==4u);
    g.current=ST_REACTOR_NIX;
    assert(st_campaign_event(&g)==ST_EVENT_REACTOR_DELIVER);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && st_game_cargo_bays(&g)==15u);
    assert(st_campaign_event(&g)==ST_EVENT_MORGAN_LASER);
    assert(st_campaign_accept(&g)==ST_TRADE_NO_SLOT);
    g.weapon[0]=-1;
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.weapon[0]==3);
    assert(st_campaign_event(&g)==ST_EVENT_NONE);
    st_save_store_slots(ram,&g);
    ram[ST_SAVE_CARGO_QUEST_OFFSET+ST_SAVE_CARGO_QUEST_BYTES]^=1u;
    assert(st_save_load_slots(&loaded,ram) && loaded.cargo_quests.reactor==4u);

    start();pickup_reactor();g.cargo_quests.reactor=19u;
    st_cargo_quests_depart(&g);assert(g.cargo_quests.reactor==20u && g.hull);
    st_cargo_quests_arrive(&g);
    assert(!g.hull && g.game_over==ST_CAREER_PENDING_DEFEAT);
    start();pickup_reactor();g.cargo_quests.reactor=19u;g.services.escape_pod=1u;
    st_cargo_quests_depart(&g);st_cargo_quests_arrive(&g);
    assert(g.hull && !g.game_over && !g.services.escape_pod && !st_reactor_active(&g));

    /* Wild v12 must survive migration to the new v13 trailer. */
    start();
    g.wild.status=2u;g.wild.location=ST_EVENT_NO_LOCATION;
    g.wild.zeethibal[0]=0x8au;g.wild.zeethibal[1]=0x55u;
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);downgrade(ST_SAVE_WILD_VERSION);
    memset(ram+ST_SAVE_CARGO_QUEST_OFFSET,255u,2u*ST_SAVE_CARGO_QUEST_BYTES);
    assert(st_save_load_slots(&loaded,ram) && loaded.wild.status==2u);
    assert(!memcmp(&g.wild,&loaded.wild,sizeof(g.wild)) && st_cargo_quests_valid(&loaded));

    /* Illegal reactor inspection uses the original arrest, with no Wild surcharge. */
    start();pickup_reactor();g.cargo_quests.reactor=2u;
    g.wild.status=2u;g.wild.location=ST_EVENT_NO_LOCATION;
    g.wild.zeethibal[0]=0x8au;g.wild.zeethibal[1]=0x55u;
    g.encounter.active=1u;g.encounter.kind=ST_ENC_POLICE;
    g.encounter.session.hostile=0u;g.encounter.ticks_left=0u;
    credits=g.credits;worth=st_game_ship_tradein(&g)+(int32_t)credits;
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_INSPECT)==ST_ENC_OUTCOME_ARRESTED);
    assert(g.credits==credits-(1UL+((uint32_t)worth*6UL/100UL)/500UL)*500UL);
    assert(!st_reactor_active(&g) && !g.encounter.active && g.days==30u && g.police_score==-5);
    assert(g.wild.status==2u && st_campaign_wild_valid(&g));
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram) && loaded.wild.status==2u);

    /* Real travel starts a pending arrival, then its last contact resolves
     * the infestation exactly once even across a save/reload. */
    start();st_tribbles_set(&g,100u);g.difficulty=0u;
    g.trader_skill=st_game_effective_skill(&g,ST_SKILL_TRADER);
    for(dest=0u;dest<ST_SYSTEMS;dest++)
        if(dest!=g.current && !st_is_wormhole_route(&g.galaxy,g.current,dest) &&
           st_within_travel_range(&g.galaxy.systems[g.current],&g.galaxy.systems[dest],g.fuel))break;
    assert(dest<ST_SYSTEMS);
    assert(st_game_travel(&g,dest)==ST_TRADE_OK);
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram));g=loaded;
    for(i=0;i<200u && g.encounter.active;i++)
        (void)st_game_encounter_action(&g,g.encounter.session.hostile?ST_ENC_ACTION_FLEE:ST_ENC_ACTION_IGNORE);
    assert(!g.encounter.active && !g.game_over && !g.cargo_quests.arrival_pending);
    pop=st_tribbles(&g);assert(pop>=101u && pop<=150u);
    (void)st_game_encounter_next(&g);
    assert(st_tribbles(&g)==pop);
    puts("PASS: tribble food/crystal conversion, trade-in, reactor deadline and cargo, laser, rescue, arrival persistence and v11/v12 migration");
    return 0;
}
