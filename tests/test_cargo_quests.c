/* Verify special cargo rules, once-per-arrival effects and save trailers. */
#include "campaign.h"
#include "cargo_quests.h"
#include "boss_quests.h"
#include "career.h"
#include "recovery.h"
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
    ram[ST_SAVE_FIELD_OFFSET(1u,criminal_quote_bits)]^=1u;
    assert(st_save_load_slots(&loaded,ram) && loaded.criminal_quote_bits==1u);
}
int main(void){
    unsigned i;
    uint32_t credits,pop;
    int32_t worth;
    uint8_t dest;
    test_quote_save();
    start();
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram) && st_cargo_quests_valid(&loaded));
    assert(!memcmp(&g.cargo_quests,&loaded.cargo_quests,sizeof(g.cargo_quests)));
    g.current=g.cargo_quests.locations[ST_TRIBBLE_OFFER];
    worth=st_game_ship_tradein(&g);
    g.credits=999u;old=g;
    assert(st_campaign_accept_status(&g,ST_EVENT_TRIBBLE_BUY)==ST_TRADE_NO_FUNDS);
    assert(st_cargo_quest_accept_status(&g,ST_EVENT_TRIBBLE_BUY)==ST_TRADE_NO_FUNDS);
    assert(!memcmp(&g,&old,sizeof(g)));
    assert(st_cargo_quest_accept(&g,ST_EVENT_TRIBBLE_BUY)==ST_TRADE_NO_FUNDS && !memcmp(&g,&old,sizeof(g)));
    assert(st_campaign_accept(&g)==ST_TRADE_NO_FUNDS && !memcmp(&g,&old,sizeof(g)));
    g.credits=1000u;
    assert(st_campaign_accept_status(&g,ST_EVENT_TRIBBLE_BUY)==ST_TRADE_OK);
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
    assert(st_campaign_accept_status(&g,ST_EVENT_REACTOR_PICKUP)==ST_TRADE_NO_SPACE);
    assert(st_cargo_quest_accept_status(&g,ST_EVENT_REACTOR_PICKUP)==ST_TRADE_NO_SPACE);
    assert(!memcmp(&g,&old,sizeof(g)));
    assert(st_cargo_quest_accept(&g,ST_EVENT_REACTOR_PICKUP)==ST_TRADE_NO_SPACE && !memcmp(&g,&old,sizeof(g)));
    assert(st_campaign_accept(&g)==ST_TRADE_NO_SPACE && !memcmp(&g,&old,sizeof(g)));
    g.cargo[0]=0u;
    assert(st_campaign_accept_status(&g,ST_EVENT_REACTOR_PICKUP)==ST_TRADE_OK);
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
    old=g;
    assert(st_morgan_laser_slot(&g)==ST_SLOTS && !memcmp(&g,&old,sizeof(g)));
    assert(st_campaign_accept_status(&g,ST_EVENT_MORGAN_LASER)==ST_TRADE_NO_SLOT);
    assert(st_campaign_accept(&g)==ST_TRADE_NO_SLOT && !memcmp(&g,&old,sizeof(g)));
    /* Empty backing-array entries beyond this hull's capacity do not fit. */
    assert(st_shiptypes[g.ship_type].weapon_slots==1u && g.weapon[1]<0);
    g.weapon[0]=-1;
    old=g;
    assert(st_morgan_laser_slot(&g)==0u && !memcmp(&g,&old,sizeof(g)));
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.weapon[0]==3);
    assert(st_campaign_event(&g)==ST_EVENT_NONE);
    st_save_store_slots(ram,&g);
    ram[ST_SAVE_FIELD_OFFSET(1u,cargo_quests)]^=1u;
    assert(st_save_load_slots(&loaded,ram) && loaded.cargo_quests.reactor==4u);

    /* Full and damaged hulls: the original values the ship before the
     * reactor explosion, but still ends the career without a pod. */
    for(i=0u;i<2u;i++){
        STHighScores scores={0};
        start();pickup_reactor();g.cargo_quests.reactor=18u;
        assert(!st_reactor_warp_warning(&g,0u));
        ++g.cargo_quests.reactor;
        assert(st_reactor_warp_warning(&g,0u) && !st_reactor_warp_warning(&g,1u));
        if(i)g.hull/=2u;
        old=g;worth=st_career_worth(&g);
        st_cargo_quests_depart(&g);assert(g.cargo_quests.reactor==20u && g.hull);
        st_cargo_quests_arrive(&g);
        assert(g.hull==old.hull && g.game_over==ST_CAREER_PENDING_DEFEAT);
        assert(!st_reactor_active(&g) && st_career_worth(&g)==worth);
        assert(st_game_travel(&g,(uint8_t)((g.current+1u)%ST_SYSTEMS))==ST_TRAVEL_INVALID);
        assert(st_career_finish(&g,&scores,ST_CAREER_DEFEAT));
        assert(scores.entries[0].worth==worth);
        memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
        assert(st_save_load_slots(&loaded,ram) && loaded.game_over==ST_CAREER_DEFEAT);
        assert(loaded.hull==old.hull && st_career_worth(&loaded)==worth);
        assert(st_career_points(&loaded)==st_career_points(&g));
        old=g;st_cargo_quests_arrive(&g);assert(!memcmp(&g,&old,sizeof(g)));
        start();pickup_reactor();g.cargo_quests.reactor=19u;
        g.services.escape_pod=1u;g.services.insurance=1u;
        if(i)g.hull/=2u;
        credits=g.credits;worth=st_recovery_ship_value(&g);
        assert(worth>0 && !st_recovery_on_loss(&g));
        st_cargo_quests_depart(&g);st_cargo_quests_arrive(&g);
        assert(g.ship_type==0u && g.hull && !g.game_over && !g.services.escape_pod);
        assert(!st_reactor_active(&g) && g.credits==credits+(uint32_t)worth-500u);
        old=g;st_cargo_quests_arrive(&g);assert(!memcmp(&g,&old,sizeof(g)));
        memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
        assert(st_save_load_slots(&loaded,ram) && loaded.credits==g.credits);
    }
    start();pickup_reactor();g.cargo_quests.reactor=19u;g.services.escape_pod=1u;
    credits=g.credits;st_cargo_quests_depart(&g);st_cargo_quests_arrive(&g);
    assert(g.hull && !g.game_over && !g.services.escape_pod && !st_reactor_active(&g));
    assert(g.credits==credits-500u);

    /* Wild and special cargo state must survive together. */
    start();
    g.wild.status=2u;g.wild.location=ST_EVENT_NO_LOCATION;
    g.wild.zeethibal[0]=0x8au;g.wild.zeethibal[1]=0x55u;
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram) && loaded.wild.status==2u);
    assert(!memcmp(&g.wild,&loaded.wild,sizeof(g.wild)) && st_cargo_quests_valid(&loaded));

    /* Hostile police surrender invokes arrest; a normal inspection confiscates the reactor. */
    start();pickup_reactor();g.cargo_quests.reactor=2u;
    g.wild.status=2u;g.wild.location=ST_EVENT_NO_LOCATION;
    g.wild.zeethibal[0]=0x8au;g.wild.zeethibal[1]=0x55u;
    g.encounter.active=1u;g.encounter.kind=ST_ENC_POLICE;
    g.encounter.session.hostile=0u;g.encounter.ticks_left=0u;
    old=g;
    credits=g.credits;
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_INSPECT)==ST_ENC_OUTCOME_SEIZED);
    assert(g.credits==credits && g.days==old.days && !st_reactor_active(&g) && g.wild.status==2u);
    g=old;g.encounter.session.hostile=1u;
    credits=g.credits;worth=st_game_ship_tradein(&g)+(int32_t)credits;
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_YIELD)==ST_ENC_OUTCOME_ARRESTED);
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
    puts("PASS: tribble food/crystal conversion, trade-in, reactor deadline and cargo, laser, rescue, arrival persistence");
    return 0;
}
