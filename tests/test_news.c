/* Newspaper cost, original visibility gates, RNG isolation and save migration. */
#include "news.h"
#include "campaign.h"
#include "cargo_quests.h"
#include "save_codec.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g,backup,restored;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static uint16_t crc(uint16_t c,const uint8_t *data,size_t n){
    while(n--){
        uint8_t i;c^=(uint16_t)*data++<<8;
        for(i=0;i<8u;i++)c=(uint16_t)((c<<1)^((c&0x8000u)?0x1021u:0u));
    }
    return c;
}
static void legacy_fixture(uint8_t version){
    uint16_t check;
    ram[4]=version;
    check=crc(0xffffu,ram+4u,8u);
    check=crc(check,ram+ST_SAVE_HEADER_BYTES,ST_SAVE_CORE_BYTES);
    ram[12]=(uint8_t)check;ram[13]=(uint8_t)(check>>8);
    check=crc(0xffffu,ram+2u*ST_SAVE_SLOT_BYTES,ST_SAVE_SCORE_BYTES);
    check=crc(check,ram+ST_SAVE_SERVICES_OFFSET,ST_SAVE_SERVICE_BYTES);
    check=crc(check,ram+ST_SAVE_CAMPAIGN_OFFSET,ST_SAVE_CAMPAIGN_BYTES);
    if(version>=ST_SAVE_NEWS_VERSION)check=crc(check,ram+ST_SAVE_NEWS_OFFSET,1u);
    ram[14]=(uint8_t)check;ram[15]=(uint8_t)(check>>8);
}
int main(void){
    uint8_t d,i,moon,world;
    uint32_t rng;
    STNewsStory story,again;
    for(d=0;d<ST_DIFFICULTIES;d++){
        assert(st_game_new(&g,44199UL,d));
        g.credits=d;
        backup=g;
        assert(st_news_buy(&g)==ST_TRADE_NO_FUNDS && !memcmp(&g,&backup,sizeof(g)));
        g.credits=1000UL;
        assert(st_news_buy(&g)==ST_TRADE_OK && g.credits==999UL-d && g.news_paid);
        backup=g;
        assert(st_news_buy(&g)==ST_TRADE_OK && !memcmp(&g,&backup,sizeof(g)));
    }
    assert(st_game_new(&g,44199UL,2u));
    for(i=0;i<ST_SYSTEMS;i++)g.galaxy.systems[i].market.status=0u;
    moon=g.campaign.locations[0];
    for(i=0;i<4u;i++)g.campaign.locations[i]=ST_EVENT_NO_LOCATION;
    world=g.cargo_quests.locations[ST_TRIBBLE_FIRST_BUYER];
    for(i=ST_TRIBBLE_FIRST_BUYER;i<ST_CARGO_QUEST_LOCATIONS;i++)
        g.cargo_quests.locations[i]=ST_EVENT_NO_LOCATION;
    assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_QUIET);
    assert(!st_news_story(&g,1u,&story));
    g.police_score=74;
    assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_QUIET);
    g.police_score=75;
    assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_HERO);
    g.police_score=110;
    assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_HERO);
    g.police_score=0;
    g.campaign.locations[0]=moon;
    assert(moon!=g.current && moon<ST_SYSTEMS);
    g.galaxy.systems[moon].x=g.galaxy.systems[g.current].x;
    g.galaxy.systems[moon].y=g.galaxy.systems[g.current].y;
    g.galaxy.systems[moon].market.status=3u;
    g.galaxy.systems[g.current].market.status=1u;
    g.fuel=0u; /* Paper uses base tank range, not remaining fuel. */
    rng=g.galaxy.rng_state;
    assert(st_news_story(&g,0u,&story) && story.kind==1u && story.world==g.current);
    assert(st_news_story(&g,1u,&story) && story.kind==ST_NEWS_MOON && story.world==moon);
    assert(st_news_story(&g,1u,&again) && !memcmp(&story,&again,sizeof(story)));
    assert(g.galaxy.rng_state==rng);
    g.galaxy.systems[moon].market.status=0u;
    assert(st_news_story(&g,1u,&story) && story.kind==ST_NEWS_MOON && story.world==moon);
    assert(world<ST_SYSTEMS && world!=moon && world!=g.current);
    g.cargo_quests.locations[ST_TRIBBLE_FIRST_BUYER]=world;
    /* A peaceful buyer in reach also advertises. Reuse the near coordinates
     * only while testing visibility, then restore them for save validation. */
    {
        uint8_t x=g.galaxy.systems[world].x,y=g.galaxy.systems[world].y,found=0u;
        g.galaxy.systems[world].x=g.galaxy.systems[g.current].x;
        g.galaxy.systems[world].y=g.galaxy.systems[g.current].y;
        for(i=0;st_news_story(&g,i,&story);i++)
            if(story.kind==ST_NEWS_TRIBBLE_BUYER && story.world==world)found=1u;
        assert(found && g.galaxy.rng_state==rng);
        g.galaxy.systems[world].x=x;g.galaxy.systems[world].y=y;
    }
    assert(st_news_buy(&g)==ST_TRADE_OK);
    st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&restored,ram) && restored.news_paid && restored.credits==g.credits);
    legacy_fixture(ST_SAVE_NEWS_VERSION);
    memset(ram+ST_SAVE_QUEST_EXTRA_OFFSET,255u,ST_SAVE_QUEST_EXTRA_BYTES);
    assert(st_save_load_slots(&restored,ram) && restored.news_paid && st_campaign_valid(&restored));
    legacy_fixture(ST_SAVE_CAMPAIGN_VERSION);ram[ST_SAVE_NEWS_OFFSET]=255u;
    assert(st_save_load_slots(&restored,ram) && !restored.news_paid &&
           !memcmp(&restored.campaign,&g.campaign,sizeof(g.campaign)));
    /* Successful arrival renews payment; failed warp doesn't. */
    assert(st_game_travel(&g,g.current)==ST_TRAVEL_INVALID && g.news_paid);
    g.fuel=st_game_fuel_tanks(&g);
    for(world=0u;world<ST_SYSTEMS;world++)
        if(world!=g.current && st_within_travel_range(&g.galaxy.systems[g.current],
           &g.galaxy.systems[world],g.fuel))break;
    assert(world<ST_SYSTEMS && st_game_travel(&g,world)==ST_TRADE_OK && !g.news_paid);
    puts("PASS: original paid newspaper, regional moon visibility, deterministic headlines and v8 migration");
    return 0;
}
