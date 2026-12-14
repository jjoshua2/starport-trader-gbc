/* Newspaper cost, original visibility gates, RNG isolation and save persistence. */
#include "news.h"
#include "news_picture.h"
#include "crew.h"
#include "campaign.h"
#include "cargo_quests.h"
#include "save_codec.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g,backup,restored;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static uint8_t has_story(const STGame *game,uint8_t prefix){
    STNewsStory story;
    uint8_t i;
    for(i=0u;i<240u && st_news_story(game,i,&story);i++)
        if(story.kind==ST_NEWS_EVENT && story.prefix==prefix)return 1u;
    return 0u;
}
static void test_picture_catalog(void){
    uint8_t seen[ST_NEWS_PICTURE_COUNT]={0},id,k,p,gov,i;
    static const uint8_t counts[]={1,4,3,1,1,1,5,2,3,4,6,10};
    for(k=1u;k<=7u;++k){
        id=st_news_picture_id(k,0u,0u,1u);assert(id<158u && !seen[id]++);
        for(p=0u;p<6u;++p){id=st_news_picture_id(k,p,0u,0u);assert(id<158u && !seen[id]++);}
    }
    for(k=8u;k<=19u;++k)for(p=0u;p<counts[k-8u];++p){
        id=st_news_picture_id(k,p,0u,1u);assert(id<158u && !seen[id]++);
    }
    for(gov=0u;gov<17u;++gov)for(p=0u;p<4u;++p){
        id=st_news_picture_id(ST_NEWS_CANNED,p,gov,1u);assert(id<158u && !seen[id]++);
    }
    for(i=0u;i<158u;++i)assert(seen[i]==1u);
    puts("PASS: all 158 original headline templates map to unique picture IDs");
}
static void test_scripted(void){
    uint8_t world,i;
    uint32_t rng;
    assert(st_game_new(&g,44199UL,2u));
    /* A devastation report must describe an actual failed invasion, not
     * a peaceful pre-warning visit or a successful rescue. */
    g.current=ST_EVENT_GEMULON;
    assert(!has_story(&g,ST_PORT_GEMULON_FAILED));
    g.campaign_extra.invasion=ST_INVASION_FAILED;
    assert(has_story(&g,ST_PORT_GEMULON_FAILED));
    g.campaign_extra.invasion=ST_INVASION_ACKNOWLEDGED;
    assert(has_story(&g,ST_PORT_GEMULON_FAILED));
    g.campaign_extra.invasion=ST_INVASION_REWARD;
    assert(!has_story(&g,ST_PORT_GEMULON_FAILED));
    g.campaign_extra.invasion=0u;
    g.current=ST_EVENT_JAPORI;g.campaign.medicine=1u;
    assert(has_story(&g,ST_PORT_MEDICINE_DELIVERY));
    assert(st_campaign_accept(&g)==ST_TRADE_OK);
    assert(g.campaign.medicine==2u && has_story(&g,ST_PORT_MEDICINE_DELIVERY));
    for(i=0u;i<=ST_PORT_LITTER;i++)g.port_news|=ST_PORT_NEWS_BIT(i);
    rng=g.galaxy.rng_state;
    for(i=0u;i<=ST_PORT_LITTER;i++)assert(has_story(&g,i));
    assert(g.galaxy.rng_state==rng);
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&restored,ram) && restored.port_news==g.port_news);
    assert(has_story(&restored,ST_PORT_LITTER));
    assert(st_game_travel(&g,g.current)==ST_TRAVEL_INVALID && g.port_news==restored.port_news);
    for(world=0u;world<ST_SYSTEMS;world++)
        if(world!=g.current && st_within_travel_range(&g.galaxy.systems[g.current],
            &g.galaxy.systems[world],g.fuel))break;
    assert(world<ST_SYSTEMS && st_game_travel(&g,world)==ST_TRADE_OK && !g.port_news);
}
static void test_detail_text(void){
    char text[ST_NEWS_DETAIL_BYTES];STNewsStory story;uint8_t i;
    assert(st_game_new(&g,44199UL,2u));
    strcpy(g.commander_name,"ABCDEFGHIJKLMNOPQRST");
    story.world=g.current;story.kind=ST_NEWS_VILLAIN;
    for(i=0u;i<4u;i++){
        story.prefix=i;assert(st_news_detail_text(&g,&story,text));
        assert(strstr(text,g.commander_name) && strlen(text)<sizeof(text));
        if(i<2u)assert(strstr(text,st_system_names[g.current]));
    }
    story.kind=ST_NEWS_HERO;
    for(i=0u;i<3u;i++){
        story.prefix=i;assert(st_news_detail_text(&g,&story,text));
        assert(strstr(text,g.commander_name));
    }
    story.kind=ST_NEWS_CAPTAIN;
    for(i=0u;i<6u;i++){
        story.prefix=i;assert(st_news_detail_text(&g,&story,text));
        assert(strstr(text,i%3u==0u?"Ahab":i%3u==1u?"Conrad":"Huie"));
    }
    story.kind=ST_NEWS_EVENT;story.prefix=ST_PORT_LITTER;
    assert(st_news_detail_text(&g,&story,text) && strstr(text,g.commander_name));
    for(i=1u;i<=7u;i++){
        story.kind=i;story.prefix=0u;assert(st_news_detail_text(&g,&story,text) && strlen(text)>0u);
    }
    story.world=(uint8_t)((g.current+1u)%ST_SYSTEMS);
    assert(!st_news_detail_text(&g,&story,text)); /* regional story keeps its existing prefix */
}
static void check_canned(uint8_t start){
    uint8_t i,seen=0u;
    STNewsStory story;
    assert(st_news_story(&g,start,&story) && story.kind==ST_NEWS_CANNED);
    for(i=start;i<start+5u && st_news_story(&g,i,&story);i++){
        assert(story.kind==ST_NEWS_CANNED && story.prefix<4u);
        assert(!(seen&(1u<<story.prefix)));seen|=(uint8_t)(1u<<story.prefix);
    }
    assert(seen && i<=start+4u);
}
static void test_buy_eligibility(void){
    uint8_t reserve,shortfall,status,d;
    uint32_t fees,cost;
    for(d=0u;d<ST_DIFFICULTIES;d++)for(reserve=0u;reserve<2u;reserve++)for(shortfall=0u;shortfall<2u;shortfall++){
        assert(st_game_new(&g,44199UL,d));
        g.credits=200000UL;g.galaxy.systems[g.current].market.tech=7u;
        assert(st_game_purchase_ship(&g,4u)==ST_TRADE_OK);
        g.services.crew_roles=1u<<ST_SKILL_PILOT;
        g.services.escape_pod=1u;g.services.insurance=1u;
        g.preferences=reserve?ST_PREF_RESERVE:0u;
        fees=st_game_next_service_cost(&g);assert(fees>st_crew_wages(&g));
        cost=(uint32_t)d+1u;g.credits=cost+(reserve?fees:0u)-shortfall;
        backup=g;status=shortfall?ST_TRADE_NO_FUNDS:ST_TRADE_OK;
        assert(st_news_buy_status(&g)==status && !memcmp(&g,&backup,sizeof(g)));
        assert(st_news_buy(&g)==status);
        if(shortfall)assert(!memcmp(&g,&backup,sizeof(g)));
        else{
            assert(g.news_paid && g.credits==backup.credits-cost);
            backup=g;
            assert(st_news_buy_status(&g)==ST_TRADE_OK && st_news_buy(&g)==ST_TRADE_OK);
            assert(!memcmp(&g,&backup,sizeof(g)));
        }
    }
    g=backup;g.encounter.active=1u;assert(st_news_buy_status(&g)==ST_TRADE_UNAVAILABLE);
    g.encounter.active=0u;g.game_over=1u;assert(st_news_buy_status(&g)==ST_TRADE_UNAVAILABLE);
}
int main(void){
    uint8_t d,i,moon,buyer,world;
    uint32_t rng;
    STNewsStory story,again;
    test_buy_eligibility();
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
    buyer=g.cargo_quests.locations[ST_TRIBBLE_FIRST_BUYER];
    /* No unrelated ads in this synthetic edition. */
    for(i=0u;i<4u;i++)g.campaign.locations[i]=ST_EVENT_NO_LOCATION;
    for(i=ST_TRIBBLE_FIRST_BUYER;i<ST_CARGO_QUEST_LOCATIONS;i++)
        g.cargo_quests.locations[i]=ST_EVENT_NO_LOCATION;
    assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_CANNED);
    check_canned(0u);
    g.police_score=74;
    assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_CANNED);
    g.police_score=75;
    assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_HERO);
    g.police_score=76;
    assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_HERO);
    g.police_score=300;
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
    check_canned(2u);
    assert(buyer!=moon && buyer!=g.current && buyer<ST_SYSTEMS);
    g.cargo_quests.locations[ST_TRIBBLE_FIRST_BUYER]=buyer;
    g.galaxy.systems[buyer].x=g.galaxy.systems[g.current].x;
    g.galaxy.systems[buyer].y=g.galaxy.systems[g.current].y;
    assert(st_news_story(&g,buyer<moon?1u:2u,&story) &&
           story.kind==ST_NEWS_TRIBBLE_BUYER && story.world==buyer);
    check_canned(3u);assert(g.galaxy.rng_state==rng);
    assert(st_news_buy(&g)==ST_TRADE_OK);
    st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&restored,ram) && restored.news_paid && restored.credits==g.credits);
    /* Successful arrival renews payment; failed warp doesn't. */
    assert(st_game_travel(&g,g.current)==ST_TRAVEL_INVALID && g.news_paid);
    g.fuel=st_game_fuel_tanks(&g);
    for(world=0u;world<ST_SYSTEMS;world++)
        if(world!=g.current && st_within_travel_range(&g.galaxy.systems[g.current],
           &g.galaxy.systems[world],g.fuel))break;
    assert(world<ST_SYSTEMS && st_game_travel(&g,world)==ST_TRADE_OK && !g.news_paid);
    test_scripted();
    test_detail_text();
    test_picture_catalog();
    puts("PASS: original paid newspaper, hero threshold, peaceful-world quest ads, deterministic headlines and save persistence");
    return 0;
}
