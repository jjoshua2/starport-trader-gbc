/* Original special-event prices, gates, cargo, skills, and save persistence. */
#include "campaign.h"
#include "cargo_quests.h"
#include "career.h"
#include "crew.h"
#include "save_codec.h"
#include "recovery.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static STGame g,backup,restored;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static unsigned skills(const STGame *game){
    return game->commander_pilot+game->commander_fighter+
        game->commander_trader+game->commander_engineer;
}
static void reset(void){
    assert(st_game_new(&g,44199UL,2u));
    assert(st_campaign_valid(&g));
    g.credits=1000000UL;
}
static void go(unsigned index){
    assert(g.campaign.locations[index]<ST_SYSTEMS);
    g.current=g.campaign.locations[index];
}
static void test_lottery(void){
    uint8_t d,world;
    uint32_t seed,rng;
    for(d=0u;d<ST_DIFFICULTIES;d++){
        uint8_t offered=0u;
        for(seed=1u;seed<=200u;seed++){
            assert(st_game_new(&g,seed,d));
            assert(g.credits==1000UL && st_campaign_valid(&g));
            assert(!st_fixed_quest_world(g.current));
            if(d>=2u){
                assert(g.lottery_location==ST_EVENT_NO_LOCATION && st_campaign_event(&g)!=ST_EVENT_LOTTERY);continue;
            }
            assert(g.lottery_location==g.current);
            assert(d<2u && g.lottery_location==g.current);
            assert(st_campaign_event(&g)==ST_EVENT_LOTTERY);
            offered=1u;
            world=g.current; rng=g.galaxy.rng_state;
            g.current=(uint8_t)((world+1u)%ST_SYSTEMS);
            assert(st_campaign_event(&g)!=ST_EVENT_LOTTERY);
            g.current=world;
            memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
            assert(st_save_load_slots(&restored,ram));
            assert(st_campaign_event(&restored)==ST_EVENT_LOTTERY);
            assert(st_campaign_accept(&restored)==ST_TRADE_OK);
            assert(restored.credits==2000UL && restored.galaxy.rng_state==rng);
            assert(restored.lottery_location==ST_EVENT_NO_LOCATION);
            assert(st_campaign_accept(&restored)==ST_TRADE_UNAVAILABLE);
            st_save_store_slots(ram,&restored);
            assert(st_save_load_slots(&g,ram) && g.credits==2000UL);
            assert(st_campaign_event(&g)!=ST_EVENT_LOTTERY);
            ram[ST_SAVE_FIELD_OFFSET(1u,lottery_location)]^=1u;
            assert(st_save_load_slots(&g,ram) && g.credits==1000UL);
            assert(st_campaign_event(&g)==ST_EVENT_LOTTERY);
            g.credits=ST_MAX_CREDITS-1u;
            assert(st_campaign_accept(&g)==ST_TRADE_OK && g.credits==ST_MAX_CREDITS);
        }
        assert(offered==(d<2u));
    }
}
static void test_offer_money(void){
    static const uint8_t events[]={ST_EVENT_MOON_SALE,ST_EVENT_SKILL,
        ST_EVENT_ERASE_RECORD,ST_EVENT_CARGO,ST_EVENT_TRIBBLE_BUY};
    static const uint8_t locations[]={0u,4u,7u,10u};
    static const uint32_t prices[]={500000UL,3000UL,5000UL,1000UL,1000UL};
    uint8_t n;
    uint32_t fees;
    for(n=0u;n<5u;n++){
        reset();
        if(n<4u)go(locations[n]);
        else g.current=g.cargo_quests.locations[ST_TRIBBLE_OFFER];
        if(events[n]==ST_EVENT_ERASE_RECORD)st_game_set_police_score(&g,-6);
        g.preferences&=(uint8_t)~ST_PREF_RESERVE;
        g.credits=prices[n]-1u;backup=g;
        assert(st_campaign_event(&g)==events[n]);
        assert(st_campaign_accept_status(&g,events[n])==ST_TRADE_NO_FUNDS);
        assert(!memcmp(&g,&backup,sizeof(g)));
        assert(st_campaign_accept(&g)==ST_TRADE_NO_FUNDS && !memcmp(&g,&backup,sizeof(g)));
        g.credits=prices[n];backup=g;
        assert(st_campaign_accept_status(&g,events[n])==ST_TRADE_OK);
        assert(!memcmp(&g,&backup,sizeof(g)));
        assert(st_campaign_accept(&g)==ST_TRADE_OK && !g.credits);
        /* Price alone is insufficient when the existing reserve preference
         * protects wages and insurance. Test both sides of that boundary. */
        g=backup;g.credits=1000000UL;
        g.galaxy.systems[g.current].market.tech=7u;
        assert(st_game_purchase_ship(&g,4u)==ST_TRADE_OK);
        g.services.crew_roles=1u<<ST_SKILL_PILOT; /* Retained legal contract. */
        g.services.escape_pod=1u;g.services.insurance=1u;
        g.preferences|=ST_PREF_RESERVE;
        fees=st_game_next_service_cost(&g);
        assert(fees>st_crew_wages(&g) && st_crew_wages(&g)>0u);
        g.credits=prices[n]+fees-1u;backup=g;
        assert(st_game_spendable(&g)==prices[n]-1u);
        assert(st_campaign_event(&g)==events[n]);
        assert(st_campaign_accept_status(&g,events[n])==ST_TRADE_NO_FUNDS);
        assert(!memcmp(&g,&backup,sizeof(g)));
        assert(st_campaign_accept(&g)==ST_TRADE_NO_FUNDS && !memcmp(&g,&backup,sizeof(g)));
        ++g.credits;backup=g;
        assert(st_campaign_accept_status(&g,events[n])==ST_TRADE_OK);
        assert(!memcmp(&g,&backup,sizeof(g)));
        assert(st_campaign_accept(&g)==ST_TRADE_OK && g.credits==fees);
    }
}
int main(void){
    uint32_t seed,old_credits;
    int32_t worth;
    unsigned i;
    STHighScores scores,loaded;
    test_lottery();
    test_offer_money();
    memset(ram,0,sizeof(ram));
    for(seed=1;seed<=32;seed++){
        assert(st_game_new(&g,seed,2u));
        assert(st_campaign_valid(&g));
        for(i=0;i<14u;i++){
            assert(g.campaign.locations[i]<ST_SYSTEMS);
            assert(g.campaign.locations[i]!=g.current);
        }
        backup=g;st_campaign_init(&g);
        assert(memcmp(&g,&backup,sizeof(g))==0);
    }
    reset();go(0);
    g.credits=1000u;
    assert(st_campaign_event(&g)==ST_EVENT_NONE);
    g.credits=400000UL;
    assert(st_campaign_event(&g)==ST_EVENT_MOON_SALE);
    backup=g;
    assert(st_campaign_accept(&g)==ST_TRADE_NO_FUNDS);
    assert(memcmp(&g,&backup,sizeof(g))==0);
    g.credits=600000UL;
    worth=st_career_worth(&g);
    assert(st_campaign_accept(&g)==ST_TRADE_OK);
    assert(g.campaign.moon_bought && g.credits==100000UL && st_career_worth(&g)==worth);
    go(1);assert(st_campaign_event(&g)==ST_EVENT_NONE);
    st_scores_clear(&scores);
    assert(!st_career_finish(&g,&scores,ST_CAREER_CHARTERED));
    st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&restored,ram));
    assert(restored.campaign.moon_bought && restored.credits==g.credits);
    restored.current=ST_EVENT_UTOPIA;
    assert(st_campaign_event(&restored)==ST_EVENT_MOON_CLAIM);
    assert(st_career_finish(&restored,&scores,ST_CAREER_CHARTERED));
    assert(scores.entries[0].ending==ST_SCORE_MOON && scores.entries[0].worth==worth);
    st_save_store_profile_slots(ram,&restored,&scores);
    assert(st_save_load_scores_slots(&loaded,ram) && loaded.entries[0].ending==ST_SCORE_MOON);
    ram[ST_SAVE_FIELD_OFFSET(1u,campaign)]^=1u;
    assert(st_save_load_slots(&restored,ram) && !restored.game_over && restored.campaign.moon_bought);

    reset();go(4);
    assert(st_campaign_event(&g)==ST_EVENT_SKILL);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && skills(&g)==21u && g.credits==997000UL);
    assert(st_campaign_accept(&g)==ST_TRADE_UNAVAILABLE);
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&restored,ram) && skills(&restored)==21u);

    reset();go(7);
    assert(st_campaign_event(&g)==ST_EVENT_NONE);
    backup=g;
    st_game_set_police_score(&g,-6);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.police_score==0);
    for(i=0;i<ST_GOODS;i++){
        uint32_t base=backup.sell_price[i];
        uint32_t buy=base*(113u-g.trader_skill)/100u;
        if(buy<=base)buy=base+1u;
        assert(g.sell_price[i]==base);
        assert(g.buy_price[i]==(backup.buy_price[i]?buy:0u));
    }
    assert(g.galaxy.rng_state==backup.galaxy.rng_state);
    assert(g.credits==995000UL);

    reset();go(10);
    g.cargo[0]=13u;
    assert(st_campaign_event(&g)==ST_EVENT_NONE);
    g.cargo[0]=12u;
    assert(st_campaign_accept(&g)==ST_TRADE_OK && st_game_hold(&g)==15u);
    old_credits=0;
    for(i=0;i<ST_GOODS;i++)old_credits+=g.cost_basis[i];
    assert(g.credits==999000UL && old_credits==1000UL);

    reset();go(13);
    g.cargo[0]=6u;
    assert(st_campaign_event(&g)==ST_EVENT_MEDICINE_PICKUP);
    backup=g;
    assert(st_campaign_accept_status(&g,ST_EVENT_MEDICINE_PICKUP)==ST_TRADE_NO_SPACE);
    assert(!memcmp(&g,&backup,sizeof(g)));
    assert(st_campaign_accept(&g)==ST_TRADE_NO_SPACE && memcmp(&g,&backup,sizeof(g))==0);
    g.cargo[0]=5u;
    backup=g;
    assert(st_campaign_accept_status(&g,ST_EVENT_MEDICINE_PICKUP)==ST_TRADE_OK);
    assert(!memcmp(&g,&backup,sizeof(g)));
    assert(st_campaign_accept(&g)==ST_TRADE_OK && st_game_cargo_bays(&g)==5u);
    g.current=ST_EVENT_JAPORI;
    assert(st_campaign_accept(&g)==ST_TRADE_OK && skills(&g)==22u && st_game_cargo_bays(&g)==15u);
    assert(st_campaign_accept(&g)==ST_TRADE_UNAVAILABLE);

    reset();go(13);assert(st_campaign_accept(&g)==ST_TRADE_OK);
    assert(g.campaign.locations[13]==g.current && st_campaign_event(&g)==ST_EVENT_NONE);
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&restored,ram) && restored.campaign.medicine==1u &&
           restored.campaign.locations[13]==g.campaign.locations[13]);
    g=restored;g.services.escape_pod=1u;g.hull=0u;
    assert(st_recovery_on_loss(&g) && !g.campaign.medicine && st_game_cargo_bays(&g)==10u);
    go(13);assert(st_campaign_event(&g)==ST_EVENT_MEDICINE_PICKUP);
    assert(st_campaign_accept(&g)==ST_TRADE_OK);
    g.current=ST_EVENT_JAPORI;
    assert(st_campaign_accept(&g)==ST_TRADE_OK && skills(&g)==22u);
    assert(g.campaign.locations[13]==ST_EVENT_NO_LOCATION);
    assert(st_campaign_accept(&g)==ST_TRADE_UNAVAILABLE);

    /* A current-format active mission without its pickup is impossible.
     * Reject the CRC-valid bad record and recover the exact original port,
     * rather than inventing a replacement world for obsolete previews. */
    reset();go(13);assert(st_campaign_accept(&g)==ST_TRADE_OK);
    backup=g;
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    g.campaign.locations[13]=ST_EVENT_NO_LOCATION;
    assert(!st_campaign_valid(&g));
    st_save_store_slots(ram,&g);
    assert(st_save_slot_valid(ram+ST_SAVE_SLOT_BYTES,0));
    assert(!st_save_load_slots(&restored,ram));
    assert(st_save_recover_slots(&restored,ram)==ST_RESTORE_RECOVERED);
    assert(!memcmp(&restored,&backup,sizeof(backup)));
    g=restored;g.services.escape_pod=1u;g.hull=0u;
    assert(st_recovery_on_loss(&g) && !g.campaign.medicine && st_campaign_valid(&g));
    assert(g.campaign.locations[13]==backup.campaign.locations[13]);
    go(13);assert(st_campaign_event(&g)==ST_EVENT_MEDICINE_PICKUP);


    reset();
    if(g.campaign.locations[14]<ST_SYSTEMS){
        go(14);g.police_score=-6;
        assert(st_campaign_event(&g)==ST_EVENT_NONE);
        g.police_score=0;
        assert(st_campaign_accept(&g)==ST_TRADE_OK && g.campaign.artifact);
        go(15);assert(g.galaxy.systems[g.current].market.tech==ST_TECH_LEVELS-1u);
        old_credits=g.credits;
        assert(st_campaign_accept(&g)==ST_TRADE_OK && !g.campaign.artifact);
        assert(g.credits==old_credits+20000UL && st_campaign_event(&g)==ST_EVENT_NONE);
    }
    /* Jarek is not a paid crewmember, but must have a berth. */
    reset();
    g.current=g.campaign_extra.jarek_location;
    assert(g.current<ST_SYSTEMS);
    g.police_score=-6;
    assert(st_campaign_event(&g)==ST_EVENT_NONE);
    g.police_score=0;
    assert(st_campaign_event(&g)==ST_EVENT_JAREK_PICKUP);
    backup=g;
    assert(st_campaign_accept_status(&g,ST_EVENT_JAREK_PICKUP)==ST_TRADE_NO_SLOT);
    assert(!memcmp(&g,&backup,sizeof(g)));
    assert(st_campaign_accept(&g)==ST_TRADE_NO_SLOT && !memcmp(&g,&backup,sizeof(g)));
    g.galaxy.systems[g.current].market.tech=7u;
    assert(st_game_purchase_ship(&g,4u)==ST_TRADE_OK);
    g.services.crew_roles=1u<<ST_SKILL_PILOT;
    assert(st_campaign_accept_status(&g,ST_EVENT_JAREK_PICKUP)==ST_TRADE_NO_SLOT);
    assert(st_campaign_accept(&g)==ST_TRADE_NO_SLOT);
    g.services.crew_roles=0u;
    g.wild.status=1u;backup=g;
    assert(st_campaign_accept_status(&g,ST_EVENT_JAREK_PICKUP)==ST_TRADE_NO_SLOT);
    assert(st_campaign_accept(&g)==ST_TRADE_NO_SLOT && !memcmp(&g,&backup,sizeof(g)));
    g.wild.status=0u;backup=g;
    assert(st_campaign_accept_status(&g,ST_EVENT_JAREK_PICKUP)==ST_TRADE_OK);
    assert(!memcmp(&g,&backup,sizeof(g)));
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.campaign_extra.jarek==1u);
    assert(st_crew_count(&g)==0u && st_crew_wages(&g)==0u && st_crew_occupied_berths(&g)==1u);
    assert(st_game_purchase_ship(&g,ST_SHIP_GNAT)==ST_TRADE_NO_SLOT);
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&restored,ram) && restored.campaign_extra.jarek==1u);
    g.current=ST_EVENT_DEVIDIA;
    assert(st_campaign_event(&g)==ST_EVENT_JAREK_DELIVERY && g.trader_skill==5u);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.trader_skill==6u);
    assert(st_crew_occupied_berths(&g)==0u && g.campaign_extra.jarek==2u);
    st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&restored,ram) && restored.trader_skill==6u);
    ram[ST_SAVE_FIELD_OFFSET(1u,campaign_extra)]^=1u;
    assert(st_save_load_slots(&restored,ram) && restored.campaign_extra.jarek==1u);

    /* Gemulon warning has six safe warp days; the seventh is too late. */
    for(seed=1;seed<=128;seed++){
        assert(st_game_new(&g,seed,2u));
        if(g.campaign_extra.invasion_location<ST_SYSTEMS)break;
    }
    assert(seed<=128u);
    g.current=g.campaign_extra.invasion_location;
    assert(st_travel_distance(&g.galaxy.systems[g.current],&g.galaxy.systems[ST_EVENT_GEMULON])>=70u);
    assert(st_campaign_event(&g)==ST_EVENT_INVASION_WARNING);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.campaign_extra.invasion==1u);
    backup=g;
    assert(st_game_travel(&g,g.current)==ST_TRAVEL_INVALID && !memcmp(&g,&backup,sizeof(g)));
    for(i=0u;i<6u;i++)st_campaign_advance(&g);
    assert(g.campaign_extra.invasion==7u);
    backup=g;
    g.current=ST_EVENT_GEMULON;
    assert(st_campaign_event(&g)==ST_EVENT_INVASION_RESCUED);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.campaign_extra.invasion==ST_INVASION_REWARD);
    assert(st_campaign_event(&g)==ST_EVENT_COMPACTOR);
    g.gadget[0]=ST_GADGET_EXTRA_BAYS;
    restored=g;
    assert(st_shiptypes[g.ship_type].gadget_slots==1u && g.gadget[1]<0);
    assert(st_campaign_accept_status(&g,ST_EVENT_COMPACTOR)==ST_TRADE_NO_SLOT);
    assert(!memcmp(&g,&restored,sizeof(g)));
    assert(st_campaign_accept(&g)==ST_TRADE_NO_SLOT && !memcmp(&g,&restored,sizeof(g)));
    g.gadget[0]=-1;
    assert(st_campaign_accept_status(&g,ST_EVENT_COMPACTOR)==ST_TRADE_OK);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.campaign_extra.invasion==ST_INVASION_COMPLETE);
    assert(g.gadget[0]==ST_GADGET_FUEL_COMPACTOR && g.fuel==18u);
    assert(st_campaign_event(&g)==ST_EVENT_NONE);
    g=backup;
    st_campaign_advance(&g);
    assert(g.campaign_extra.invasion==ST_INVASION_FAILED);
    assert(g.galaxy.systems[ST_EVENT_GEMULON].market.tech==0u &&
           g.galaxy.systems[ST_EVENT_GEMULON].market.politics==0u);
    g.current=ST_EVENT_GEMULON;
    assert(st_campaign_event(&g)==ST_EVENT_INVASION_FAILED);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.campaign_extra.invasion==ST_INVASION_ACKNOWLEDGED);
    assert(st_campaign_event(&g)==ST_EVENT_NONE);
    puts("PASS: original port events, moon ending, Jarek berths and trader reward, invasion deadline and fuel compactor, save rollback");
    return 0;
}
