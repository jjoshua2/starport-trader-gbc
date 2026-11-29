/* Original boss quests: placement, combat, rescue-independent progress, rewards and SRAM. */
#include "boss_quests.h"
#include "campaign.h"
#include "news.h"
#include "save_codec.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g,loaded,old;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static void fresh(void){
    assert(st_game_new(&g,1234567UL,2u));
    assert(st_boss_valid(&g));
}
static void contact(uint8_t world,uint8_t kind){
    g.current=world;
    memset(&g.encounter,0,sizeof(g.encounter));
    g.encounter.ticks_left=1u;
    assert(st_game_encounter_next(&g));
    assert(g.encounter.kind==kind && g.encounter.active && !g.encounter.ticks_left);
}
static void defeat_boss(uint8_t kind){
    unsigned i;
    STEncounterSession *s=&g.encounter.session;
    /* Wounded test target; ordinary attack rules resolve the last hit. */
    s->opponent.ship.hull=1u;
    for(i=0u;i<ST_SLOTS;i++){
        s->opponent.ship.weapon[i]=-1;
        s->opponent.ship.shield_strength[i]=0u;
    }
    s->player.fighter=20u;s->player.engineer=10u;
    s->player.weapon[0]=3;
    for(i=0u;i<100u && g.encounter.active;i++)
        (void)st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK);
    assert(!g.encounter.active && !g.game_over);
    assert(g.encounter.session.opponent.kind==kind);
}
static uint16_t crc(uint16_t c,const uint8_t *data,size_t n){
    while(n--){
        uint8_t i;c^=(uint16_t)*data++<<8;
        for(i=0u;i<8u;i++)c=(uint16_t)((c<<1)^((c&0x8000u)?0x1021u:0u));
    }
    return c;
}
static void legacy_v15(void){
    uint16_t check;
    ram[4]=ST_SAVE_LOTTERY_VERSION;
    check=crc(0xffffu,ram+4u,8u);
    check=crc(check,ram+ST_SAVE_HEADER_BYTES,ST_SAVE_CORE_BYTES);
    ram[12]=(uint8_t)check;ram[13]=(uint8_t)(check>>8);
    check=crc(0xffffu,ram+2u*ST_SAVE_SLOT_BYTES,ST_SAVE_SCORE_BYTES);
    check=crc(check,ram+ST_SAVE_SERVICES_OFFSET,ST_SAVE_SERVICE_BYTES);
    check=crc(check,ram+ST_SAVE_CAMPAIGN_OFFSET,ST_SAVE_CAMPAIGN_BYTES);
    check=crc(check,ram+ST_SAVE_NEWS_OFFSET,1u);
    check=crc(check,ram+ST_SAVE_QUEST_EXTRA_OFFSET,ST_SAVE_QUEST_EXTRA_BYTES);
    check=crc(check,ram+ST_SAVE_MERC_OFFSET,ST_SAVE_MERC_BYTES);
    check=crc(check,ram+ST_SAVE_WILD_OFFSET,ST_SAVE_WILD_BYTES);
    check=crc(check,ram+ST_SAVE_CARGO_QUEST_OFFSET,ST_SAVE_CARGO_QUEST_BYTES);
    check=crc(check,ram+ST_SAVE_QUOTE_BITS_OFFSET,ST_SAVE_QUOTE_BITS_BYTES);
    check=crc(check,ram+ST_SAVE_LOTTERY_OFFSET,1u);
    ram[14]=(uint8_t)check;ram[15]=(uint8_t)(check>>8);
}
int main(void){
    uint32_t seed,credits,rng;
    uint8_t i;
    STNewsStory story;
    for(seed=1u;seed<=60u;seed++){
        assert(st_game_new(&g,seed,2u) && st_boss_valid(&g));
        assert(g.bosses.monster_offer<ST_SYSTEMS && g.bosses.dragonfly_offer<ST_SYSTEMS);
        assert(!st_boss_reserved(&g,g.current));
        rng=g.galaxy.rng_state;old=g;st_boss_init(&g);
        assert(g.galaxy.rng_state==rng && !memcmp(&old.bosses,&g.bosses,sizeof(g.bosses)));
    }
    fresh();memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);legacy_v15();
    memset(ram+ST_SAVE_BOSS_OFFSET,255u,2u*ST_SAVE_BOSS_BYTES);
    assert(st_save_load_slots(&loaded,ram) && st_boss_valid(&loaded));
    assert(!memcmp(&g.bosses,&loaded.bosses,sizeof(g.bosses)));
    g.current=g.bosses.monster_offer;
    assert(st_campaign_event(&g)==ST_EVENT_MONSTER_OFFER);
    assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_MONSTER);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.bosses.monster==1u);
    contact(ST_BOSS_ACAMAR,ST_ENC_MONSTER);
    assert(g.encounter.session.opponent.ship.hull==500u && g.encounter.session.opponent.ship.weapon[2]==2);
    /* Preserve a damaged monster when escaping; only it heals between warps. */
    g.encounter.session.opponent.ship.hull=200u;
    g.encounter.session.difficulty=0u;
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_FLEE)==ST_ENC_OUTCOME_ESCAPED);
    assert(st_monster_hull(&g)==200u);
    st_boss_advance(&g);assert(st_monster_hull(&g)==210u);
    contact(ST_BOSS_ACAMAR,ST_ENC_MONSTER);
    assert(g.encounter.session.opponent.ship.hull==210u);
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram) && loaded.encounter.kind==ST_ENC_MONSTER && st_monster_hull(&loaded)==210u);
    g=loaded;credits=g.credits;
    defeat_boss(ST_ENC_MONSTER);
    assert(g.police_score==1 && g.credits==credits && g.reputation==6u);
    assert(g.bosses.monster==ST_MONSTER_KILLED && st_monster_hull(&g)==0u);
    assert(st_campaign_event(&g)==ST_EVENT_MONSTER_REWARD);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.credits==credits+15000UL);
    assert(st_campaign_event(&g)==ST_EVENT_NONE && st_boss_valid(&g));
    st_save_store_slots(ram,&g);ram[ST_SAVE_BOSS_OFFSET+ST_SAVE_BOSS_BYTES]^=1u;
    assert(st_save_load_slots(&loaded,ram) && loaded.encounter.kind==ST_ENC_MONSTER);

    fresh();g.current=g.bosses.dragonfly_offer;
    st_game_set_police_score(&g,-6);
    assert(st_campaign_event(&g)==ST_EVENT_NONE);
    for(i=0u;st_news_story(&g,i,&story);i++)assert(story.kind!=ST_NEWS_DRAGONFLY);
    st_game_set_police_score(&g,0);
    assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_DRAGONFLY);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.bosses.dragonfly==1u);
    g.current=ST_BOSS_REGULAS;assert(st_campaign_event(&g)==ST_EVENT_NONE);
    g.current=ST_BOSS_BARATAS;assert(st_campaign_accept(&g)==ST_TRADE_OK && g.bosses.dragonfly==2u);
    g.current=ST_BOSS_MELINA;assert(st_campaign_accept(&g)==ST_TRADE_OK && g.bosses.dragonfly==3u);
    g.current=ST_BOSS_REGULAS;assert(st_campaign_accept(&g)==ST_TRADE_OK && g.bosses.dragonfly==4u);
    contact(ST_BOSS_ZALKON,ST_ENC_DRAGONFLY);
    assert(g.encounter.session.opponent.ship.hull==10u);
    for(i=0u;i<3u;i++)assert(g.encounter.session.opponent.ship.shield_strength[i]==350u);
    defeat_boss(ST_ENC_DRAGONFLY);
    assert(g.bosses.dragonfly==ST_DRAGONFLY_KILLED && g.police_score==1);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.bosses.dragonfly==ST_DRAGONFLY_REWARD);
    old=g;assert(st_campaign_accept(&g)==ST_TRADE_NO_SLOT && !memcmp(&g,&old,sizeof(g)));
    g.credits=1000000UL;g.galaxy.systems[g.current].market.tech=7u;
    assert(st_game_purchase_ship(&g,2u)==ST_TRADE_OK);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.shield[0]==2 && g.shield_strength[0]==350u);
    assert(st_campaign_event(&g)==ST_EVENT_NONE && st_boss_valid(&g));
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram) && loaded.bosses.dragonfly==ST_DRAGONFLY_COMPLETE);
    puts("PASS: Space Monster and Dragonfly placements, original boss gear, combat, healing, staged rewards, news and v15 migration");
    return 0;
}
