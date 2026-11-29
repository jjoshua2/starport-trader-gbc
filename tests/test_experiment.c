/* Dr. Fehler, timed quest, one-use singularity, fabric rip and SRAM parity. */
#include "experiment.h"
#include "campaign.h"
#include "cargo_quests.h"
#include "boss_quests.h"
#include "news.h"
#include "save_codec.h"
#include "bank_rules.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static STGame g,old,loaded;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];

static void fresh(void){
    uint32_t seed;
    for(seed=1u;seed<=128u;seed++){
        assert(st_game_new(&g,seed,2u) && st_experiment_valid(&g));
        if(g.experiment_offer<ST_SYSTEMS)break;
    }
    assert(seed<=128u);
}
static void accept(void){
    g.current=g.experiment_offer;
    st_game_set_police_score(&g,-6);
    assert(st_campaign_event(&g)==ST_EVENT_NONE);
    st_game_set_police_score(&g,0);
    assert(st_campaign_event(&g)==ST_EVENT_EXPERIMENT_OFFER);
    assert(st_campaign_accept(&g)==ST_TRADE_OK);
    assert(st_experiment_open(&g) && st_campaign_open_quests(&g)==1u);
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
    if(version>=ST_SAVE_SCARAB_VERSION)check=crc(check,ram+ST_SAVE_SCARAB_OFFSET,ST_SAVE_SCARAB_BYTES);
    if(version>=ST_SAVE_EXPERIMENT_VERSION)check=crc(check,ram+ST_SAVE_EXPERIMENT_OFFSET,ST_SAVE_EXPERIMENT_BYTES);
    ram[14]=(uint8_t)check;ram[15]=(uint8_t)(check>>8);
}

static void test_migration(void){
    fresh();
    g.monster_offer=ST_EVENT_NO_LOCATION;g.monster_status=1u;
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    downgrade(ST_SAVE_SCARAB_VERSION);
    memset(ram+ST_SAVE_EXPERIMENT_OFFSET,255u,2u*ST_SAVE_EXPERIMENT_BYTES);
    assert(st_save_load_slots(&loaded,ram) && loaded.monster_status==1u);
    assert(st_experiment_valid(&loaded) && !loaded.experiment_status);
    assert(loaded.galaxy.rng_state==g.galaxy.rng_state);
    g.experiment_offer=ST_EVENT_NO_LOCATION;g.experiment_status=ST_EX_READY;
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    downgrade(ST_SAVE_EXPERIMENT_VERSION);
    memset(ram+ST_SAVE_RARE_OFFSET,255u,2u);
    assert(st_save_load_slots(&loaded,ram) && loaded.experiment_status==ST_EX_READY);
    assert(!loaded.rare_seen && loaded.galaxy.rng_state==g.galaxy.rng_state);
}
static void test_success(void){
    uint8_t i,dest=ST_EVENT_NO_LOCATION;
    STNewsStory story;
    fresh();accept();
    st_experiment_advance(&g,9u);
    assert(g.experiment_status==10u && st_experiment_open(&g));
    st_experiment_advance(&g,1u);
    assert(g.experiment_status==11u && st_experiment_open(&g));
    g.current=ST_EX_DALED;
    assert(st_campaign_event(&g)==ST_EVENT_EXPERIMENT_STOP);
    assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_EXPERIMENT && !story.prefix);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.experiment_status==ST_EX_READY);
    assert(st_campaign_event(&g)==ST_EVENT_NONE);
    g.fuel=0u;g.debt=100u;g.days=100u;
    g.services.escape_pod=g.services.insurance=1u;g.services.no_claim=42u;
    g.campaign_extra.invasion=2u;g.campaign_extra.invasion_location=ST_EVENT_NO_LOCATION;
    g.cargo_quests.reactor=8u;g.cargo_quests.locations[ST_REACTOR_OFFER]=ST_EVENT_NO_LOCATION;
    g.credits=100000UL;
    for(i=0u;i<ST_SYSTEMS;i++)if(i!=g.current &&
        !st_is_wormhole_route(&g.galaxy,g.current,i) &&
        st_travel_distance(&g.galaxy.systems[g.current],&g.galaxy.systems[i])>st_game_fuel_tanks(&g)){
        dest=i;break;
    }
    assert(dest<ST_SYSTEMS);
    old=g;
    assert(st_game_travel(&g,dest)==ST_TRAVEL_TOO_FAR && !memcmp(&g,&old,sizeof(g)));
    g.debt=ST_BANK_MAX_DEBT_FOR_TRAVEL+1u;old=g;
    assert(st_game_singularity(&g,dest)==ST_TRAVEL_DEBT_LIMIT && !memcmp(&g,&old,sizeof(g)));
    g.debt=100u;g.credits=0u;old=g;
    assert(st_game_singularity(&g,dest)==ST_TRAVEL_NO_FUNDS && !memcmp(&g,&old,sizeof(g)));
    g.credits=100000UL;old=g;
    assert(st_game_singularity(&g,g.current)==ST_TRAVEL_INVALID && !memcmp(&g,&old,sizeof(g)));
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram) && loaded.experiment_status==ST_EX_READY);
    assert(st_game_singularity(&g,dest)==ST_TRADE_OK && g.current==dest);
    assert(g.experiment_status==ST_EX_USED && (g.experiment_news&ST_EX_NEWS_JUMP));
    assert(g.days==old.days && g.fuel==old.fuel && g.credits==old.credits && g.debt==old.debt);
    assert(g.services.no_claim==old.services.no_claim && g.services.fees_paid==old.services.fees_paid);
    assert(g.campaign_extra.invasion==old.campaign_extra.invasion && g.cargo_quests.reactor==old.cargo_quests.reactor);
    old=g;assert(st_game_singularity(&g,ST_EX_DALED)==ST_TRAVEL_INVALID && !memcmp(&g,&old,sizeof(g)));
    assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_EXPERIMENT && story.prefix==2u);
    st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram) && loaded.experiment_status==ST_EX_USED);
    ram[ST_SAVE_EXPERIMENT_OFFSET+ST_SAVE_EXPERIMENT_BYTES]^=1u;
    assert(st_save_load_slots(&loaded,ram) && loaded.experiment_status==ST_EX_READY);
}
static void test_failure(void){
    uint8_t dest,actual,expected;
    STNewsStory story;
    fresh();accept();
    st_experiment_advance(&g,10u);
    assert(g.experiment_status==11u);
    g.current=g.galaxy.wormholes[0];dest=g.galaxy.wormholes[1];
    g.credits=100000UL;g.fuel=0u;
    /* First rip is guaranteed. Replay exactly its RNG draws and new market
     * generation, not the intended destination's prices. */
    old=g;old.days++;
    old.galaxy.systems[old.current].countdown=3u+old.difficulty;
    old.experiment_news=0u;
    st_experiment_advance(&old,1u);
    actual=st_experiment_redirect(&old,dest);
    old.current=actual;st_advance_worlds(&old.galaxy,old.difficulty);st_game_quotes(&old);
    assert(st_game_travel(&g,dest)==ST_TRADE_OK && g.current==actual);
    assert(g.experiment_status==ST_EX_FAILED && g.rip_probability==25u);
    assert((g.experiment_news&(ST_EX_NEWS_FAILURE|ST_EX_NEWS_RIP))==(ST_EX_NEWS_FAILURE|ST_EX_NEWS_RIP));
    assert(!memcmp(g.sell_price,old.sell_price,sizeof(g.sell_price)));
    assert(!memcmp(g.buy_price,old.buy_price,sizeof(g.buy_price)));
    assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_EXPERIMENT && story.prefix==1u);
    st_experiment_advance(&g,1u);assert(g.rip_probability==24u);
    old=g;expected=st_experiment_redirect(&old,dest);
    assert(st_experiment_redirect(&g,dest)==expected && old.galaxy.rng_state==g.galaxy.rng_state);
    st_experiment_advance(&g,100u);assert(!g.rip_probability);
    old=g;assert(st_experiment_redirect(&g,dest)==dest && !memcmp(&g,&old,sizeof(g)));
    memset(&g.encounter,0,sizeof(g.encounter));g.current=ST_EX_DALED;
    assert(st_campaign_event(&g)==ST_EVENT_EXPERIMENT_FAILED);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.experiment_status==ST_EX_ACKNOWLEDGED);
    assert(st_campaign_event(&g)==ST_EVENT_NONE && st_experiment_valid(&g));
}
int main(void){
    uint32_t seed,rng;
    for(seed=1u;seed<=60u;seed++){
        assert(st_game_new(&g,seed,2u) && st_experiment_valid(&g));
        rng=g.galaxy.rng_state;old=g;st_experiment_init(&g);
        assert(g.galaxy.rng_state==rng && !memcmp(&g,&old,sizeof(g)));
        if(g.experiment_offer<ST_SYSTEMS)assert(st_travel_distance(&g.galaxy.systems[g.experiment_offer],&g.galaxy.systems[ST_EX_DALED])>=70u);
    }
    test_migration();test_success();test_failure();
    puts("PASS: Dr. Fehler deadline, singularity preflight and no-cost travel, forced/decaying rips, actual destination quotes, SRAM migration and rollback");
    return 0;
}
