/* Scarab wormhole route, original vulnerability, current-hull upgrade and saves. */
#include "boss_quests.h"
#include "campaign.h"
#include "news.h"
#include "recovery.h"
#include "save_codec.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g,old,loaded;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static void start(void){
    uint32_t seed;
    for(seed=1u;seed<=128u;seed++){
        assert(st_game_new(&g,seed,2u) && st_scarab_valid(&g));
        if(g.scarab_exit<ST_SYSTEMS)break;
    }
    assert(seed<=128u);
    g.credits=1000000UL;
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
static void test_v16_migration(void){
    start();g.dragonfly_status=1u;g.dragonfly_offer=ST_EVENT_NO_LOCATION;
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    downgrade(ST_SAVE_BOSS_VERSION);
    memset(ram+ST_SAVE_SCARAB_OFFSET,0xff,2u*ST_SAVE_SCARAB_BYTES);
    assert(st_save_load_slots(&loaded,ram) && loaded.dragonfly_status==1u);
    assert(st_scarab_valid(&loaded) && !loaded.scarab_status);
    assert(loaded.galaxy.rng_state==g.galaxy.rng_state);
}
static void take(void){
    g.current=g.scarab_offer;
    STNewsStory story;
    uint8_t i;
    g.reputation=39u;assert(st_campaign_event(&g)==ST_EVENT_NONE);
    for(i=0u;i<240u && st_news_story(&g,i,&story);i++)assert(story.kind!=ST_NEWS_SCARAB);
    g.reputation=40u;assert(st_campaign_event(&g)==ST_EVENT_SCARAB_OFFER);
    assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_SCARAB && !story.prefix);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.scarab_status==ST_SCARAB_HUNT);
}
static uint16_t high(void *ctx,uint16_t n){(void)ctx;return n?(uint16_t)(n-1u):0u;}
int main(void){
    uint32_t seed,rng,credits;
    int32_t tradein;
    int16_t police;
    uint16_t reputation;
    uint8_t i,source,dest;
    STEncounterShip player,boss;
    STAttackRules rules={2u,0u,0u,0u,0u};
    STAttackResult hit;
    test_v16_migration();
    for(seed=1u;seed<=60u;seed++){
        assert(st_game_new(&g,seed,2u) && st_scarab_valid(&g));
        old=g;rng=g.galaxy.rng_state;st_scarab_init(&g);
        assert(g.galaxy.rng_state==rng && !memcmp(&old,&g,sizeof(g)));
    }
    start();
    /* No available wormhole: omit the quest, never overwrite other events. */
    for(i=0u;i<ST_WORMHOLES;i++)g.galaxy.wormholes[i]=ST_BOSS_ACAMAR;
    st_scarab_init(&g);assert(g.scarab_exit==ST_EVENT_NO_LOCATION && g.scarab_offer==ST_EVENT_NO_LOCATION);
    assert(st_scarab_valid(&g));
    start();take();
    dest=g.scarab_exit;
    g.current=dest;
    st_game_begin_encounter_route_via(&g,0u);
    assert(g.encounter.kind!=ST_ENC_SCARAB);
    memset(&g.encounter,0,sizeof(g.encounter));
    for(i=0u;i<ST_WORMHOLES;i++)if(g.galaxy.wormholes[i]==dest)break;
    assert(i<ST_WORMHOLES);
    source=g.galaxy.wormholes[(i+ST_WORMHOLES-1u)%ST_WORMHOLES];
    g.current=source;g.fuel=0u;
    assert(st_game_travel(&g,dest)==ST_TRADE_OK);
    assert(g.encounter.active && g.encounter.kind==ST_ENC_SCARAB &&
           g.encounter.ticks_left==ST_ROUTE_ROLLS-1u);
    assert(g.encounter.session.opponent.ship.hull==400u);
    assert(g.encounter.session.opponent.ship.weapon[0]==2 && g.encounter.session.opponent.ship.weapon[1]==2);
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram) && loaded.encounter.kind==ST_ENC_SCARAB);
    g=loaded;
    player=g.encounter.session.player;boss=g.encounter.session.opponent.ship;
    player.fighter=100u;player.weapon[0]=1;player.weapon[1]=-1;
    hit=st_enc_attack(&player,&boss,rules,high,0);assert(!hit.hull_damage && boss.hull==400u);
    player.weapon[0]=2;
    hit=st_enc_attack(&player,&boss,rules,high,0);assert(!hit.hull_damage && boss.hull==400u);
    player.weapon[0]=0;
    hit=st_enc_attack(&player,&boss,rules,high,0);assert(hit.hull_damage>0u);
    /* A weakened test boss still goes through the real attack and victory path. */
    g.encounter.session.opponent.ship.hull=1u;
    g.encounter.session.opponent.ship.weapon[0]=g.encounter.session.opponent.ship.weapon[1]=-1;
    g.encounter.session.player.fighter=100u;
    g.encounter.ticks_left=0u;credits=g.credits;
    police=g.police_score;reputation=g.reputation;
    for(i=0u;i<100u && g.encounter.active;i++)
        (void)st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK);
    assert(!g.encounter.active && g.scarab_status==ST_SCARAB_KILLED && g.credits==credits);
    assert(g.police_score==police+1 && g.reputation>reputation);
    assert(st_campaign_event(&g)==ST_EVENT_SCARAB_DESTROYED);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.scarab_status==ST_SCARAB_REWARD);
    g.hull=80u;tradein=st_game_ship_tradein(&g);
    assert(st_campaign_event(&g)==ST_EVENT_HULL_UPGRADE);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.hull==130u && st_game_hull_max(&g)==150u);
    assert(st_game_ship_tradein(&g)==tradein);
    assert(st_campaign_event(&g)==ST_EVENT_NONE && st_scarab_valid(&g));
    credits=g.credits;
    assert(st_game_repair(&g,65535u)==ST_TRADE_OK && g.hull==150u);
    assert(g.credits==credits-20UL*st_shiptypes[g.ship_type].repair_cost);
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram) && loaded.hull==150u && st_game_hull_max(&loaded)==150u);
    /* A normal encounter must use the upgraded cap, not the base hull. */
    g=loaded;st_game_begin_encounter_route(&g);
    if(g.encounter.active)assert(g.encounter.session.player.max_hull==150u);
    g=loaded;g.galaxy.systems[g.current].market.tech=7u;
    assert(st_game_purchase_ship(&g,2u)==ST_TRADE_OK && g.scarab_status==ST_SCARAB_SPENT);
    assert(st_game_hull_max(&g)==st_shiptypes[2].hull_strength && g.hull==st_game_hull_max(&g));
    st_save_store_slots(ram,&g);ram[ST_SAVE_SCARAB_OFFSET+ST_SAVE_SCARAB_BYTES]^=1u;
    assert(st_save_load_slots(&g,ram) && g.scarab_status==ST_SCARAB_UPGRADED);
    g.hull=0u;g.services.escape_pod=1u;
    assert(st_recovery_on_loss(&g) && g.scarab_status==ST_SCARAB_SPENT);
    assert(g.hull==st_game_hull_max(&g));
    puts("PASS: Scarab collision-safe placement, wormhole encounter, laser vulnerability, permanent-on-current-hull upgrade, repair, replacement and SRAM");
    return 0;
}
