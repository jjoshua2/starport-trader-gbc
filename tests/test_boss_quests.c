/* Host and cartridge-state regressions for the original bosses. GPL-2.0-or-later. */
#include "boss_quests.h"
#include "campaign.h"
#include "news.h"
#include "recovery.h"
#include "save_codec.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g,h;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static void start(void){
    assert(st_game_new(&g,44199UL,0u));
    assert(st_boss_valid(&g));
}
static void arrive(uint8_t world){
    g.current=world;g.encounter.active=0u;g.encounter.ticks_left=1u;
    assert(st_game_encounter_next(&g));
}
static void win(void){
    STEncounterSession *s=&g.encounter.session;
    uint8_t i;
    int16_t record=g.police_score;
    uint16_t rep=g.reputation;
    uint32_t credits=g.credits;
    /* Use real combat against a weakened, unarmed boss, not a fake WON flag. */
    s->opponent.ship.hull=1u;s->opponent.ship.engineer=1u;s->opponent.ship.pilot=1u;
    s->player.fighter=100u;
    for(i=0;i<ST_SLOTS;i++){s->opponent.ship.weapon[i]=-1;s->opponent.ship.shield[i]=-1;s->opponent.ship.shield_strength[i]=0u;}
    for(i=0;i<100u && g.encounter.active;i++)
        (void)st_game_encounter_action(&g,ST_ENC_ACTION_ATTACK);
    assert(!g.encounter.active && !g.game_over);
    assert(g.credits==credits && g.police_score==record+1 && g.reputation>rep);
}
static void test_boss_news(void){
    STNewsStory story;
    uint32_t rng;
    uint8_t i;
    start();g.current=g.dragonfly_offer;rng=g.galaxy.rng_state;
    assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_DRAGONFLY && !story.prefix);
    st_game_set_police_score(&g,-6);
    for(i=0u;st_news_story(&g,i,&story) && i<240u;i++)assert(story.kind!=ST_NEWS_DRAGONFLY);
    assert(g.galaxy.rng_state==rng);
    st_game_set_police_score(&g,0);
    assert(st_campaign_accept(&g)==ST_TRADE_OK);
    for(i=1u;i<=3u;i++){
        g.current=st_boss_dragonfly_target(i);
        assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_DRAGONFLY && story.prefix==i);
        assert(st_campaign_accept(&g)==ST_TRADE_OK);
    }
    g.current=ST_BOSS_ZALKON;
    assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_DRAGONFLY && story.prefix==4u);
    g.dragonfly_status=5u;
    assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_BOSS_WIN && story.prefix==1u);
    start();g.current=g.monster_offer;
    assert(st_campaign_accept(&g)==ST_TRADE_OK);
    g.current=ST_BOSS_ACAMAR;
    assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_MONSTER);
    g.monster_status=2u;st_boss_set_monster_hull(&g,0u);
    assert(st_news_story(&g,0u,&story) && story.kind==ST_NEWS_BOSS_WIN && !story.prefix);
}
static void test_scarab(void){
    uint32_t seed,credits,rng;
    uint8_t i,from,dest;
    int32_t worth;
    for(seed=1u;seed<=256u;seed++){
        assert(st_game_new(&g,seed,0u) && st_scarab_valid(&g));
        if(g.scarab_offer<ST_SYSTEMS)break;
    }
    assert(seed<=256u);
    rng=g.galaxy.rng_state;h=g;st_scarab_init(&g);
    assert(!memcmp(&g,&h,sizeof(g)) && rng==g.galaxy.rng_state);
    g.current=g.scarab_offer;g.reputation=39u;
    assert(st_campaign_event(&g)==ST_EVENT_NONE);
    g.reputation=40u;assert(st_campaign_event(&g)==ST_EVENT_SCARAB_OFFER);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && st_campaign_open_quests(&g)==1u);
    dest=g.scarab_destination;g.current=dest;
    st_game_begin_encounter_route(&g);
    assert(g.encounter.kind!=ST_ENC_SCARAB);
    g.encounter.active=0u;g.encounter.ticks_left=0u;
    for(i=0u;i<ST_WORMHOLES;i++)if(g.galaxy.wormholes[(i+1u)%ST_WORMHOLES]==dest)break;
    assert(i<ST_WORMHOLES);
    from=g.galaxy.wormholes[i];g.current=from;
    assert(st_game_travel(&g,dest)==ST_TRADE_OK);
    assert(g.encounter.active && g.encounter.kind==ST_ENC_SCARAB && g.encounter.ticks_left==ST_ROUTE_ROLLS-1u);
    assert(g.encounter.session.opponent.ship.hull==400u);
    assert(g.encounter.session.opponent.ship.weapon[0]==2 && g.encounter.session.opponent.ship.weapon[1]==2 &&
           g.encounter.session.opponent.ship.weapon[2]==-1);
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&h,ram) && h.encounter.kind==ST_ENC_SCARAB && st_scarab_valid(&h));
    g=h;g.encounter.ticks_left=0u;
    win();assert(g.scarab_status==ST_SCARAB_KILLED && st_campaign_event(&g)==ST_EVENT_SCARAB_REWARD);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && st_campaign_event(&g)==ST_EVENT_HULL_UPGRADE);
    g.hull=80u;worth=st_game_ship_tradein(&g);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.hull==130u && st_game_max_hull(&g)==150u);
    assert(st_game_ship_tradein(&g)==worth && st_campaign_event(&g)==ST_EVENT_NONE);
    credits=g.credits;
    assert(st_game_repair(&g,50u)==ST_TRADE_OK && g.hull==150u);
    assert(g.credits==credits-20UL*st_shiptypes[g.ship_type].repair_cost);
    st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&h,ram) && h.hull==150u && h.scarab_status==ST_SCARAB_UPGRADED);
    g=h;g.credits=1000000UL;
    g.galaxy.systems[g.current].market.tech=7u;
    assert(st_game_purchase_ship(&g,2u)==ST_TRADE_OK && g.scarab_status==ST_SCARAB_COMPLETE);
    assert(st_game_max_hull(&g)==st_shiptypes[2].hull_strength);
    g=h;g.services.escape_pod=1u;g.hull=0u;
    assert(st_recovery_on_loss(&g) && g.scarab_status==ST_SCARAB_COMPLETE);
    assert(st_game_max_hull(&g)==g.hull);
    ram[ST_SAVE_SCARAB_OFFSET+ST_SAVE_SCARAB_BYTES]^=1u;
    assert(st_save_load_slots(&h,ram) && h.scarab_status==ST_SCARAB_ACTIVE);
}
int main(void){
    uint8_t i,d;
    uint32_t seed,rng;
    test_boss_news();
    test_scarab();
    for(d=0u;d<ST_DIFFICULTIES;d++)for(seed=1;seed<=16u;seed++){
        assert(st_game_new(&g,seed,d));
        assert(st_boss_valid(&g) && g.monster_offer<ST_SYSTEMS && g.dragonfly_offer<ST_SYSTEMS);
        assert(g.monster_offer!=g.current && g.dragonfly_offer!=g.current);
        rng=g.galaxy.rng_state;h=g;st_boss_init(&g);
        assert(g.galaxy.rng_state==rng && !memcmp(&g,&h,sizeof(g)));
    }
    start();g.current=g.monster_offer;
    assert(st_campaign_event(&g)==ST_EVENT_MONSTER_OFFER);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && st_campaign_open_quests(&g)==1u);
    arrive(ST_BOSS_ACAMAR);
    assert(g.encounter.kind==ST_ENC_MONSTER && g.encounter.session.hostile);
    assert(g.encounter.session.opponent.ship.hull==500u);
    for(i=0;i<ST_SLOTS;i++)assert(g.encounter.session.opponent.ship.weapon[i]==2);
    g.encounter.session.opponent.ship.hull=200u;
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&h,ram) && h.encounter.session.opponent.ship.hull==200u);
    g=h;assert(st_game_encounter_action(&g,ST_ENC_ACTION_FLEE)==ST_ENC_OUTCOME_ESCAPED);
    assert(!g.encounter.active && st_boss_monster_hull(&g)==200u);
    st_boss_advance(&g);assert(st_boss_monster_hull(&g)==210u);
    arrive(ST_BOSS_ACAMAR);assert(g.encounter.session.opponent.ship.hull==210u);
    win();assert(g.monster_status==2u && st_campaign_event(&g)==ST_EVENT_MONSTER_REWARD);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.credits==16000UL);
    assert(st_campaign_event(&g)!=ST_EVENT_MONSTER_REWARD && st_boss_valid(&g));
    st_save_store_slots(ram,&g);assert(st_save_load_slots(&h,ram) && h.monster_status==3u);
    ram[ST_SAVE_BOSS_OFFSET+ST_SAVE_BOSS_BYTES]^=1u;
    assert(st_save_load_slots(&h,ram) && h.monster_status==1u);
    start();g.current=g.dragonfly_offer;g.police_score=-6;
    assert(st_campaign_event(&g)==ST_EVENT_NONE);
    st_game_set_police_score(&g,0);assert(st_campaign_event(&g)==ST_EVENT_DRAGONFLY_OFFER);
    assert(st_campaign_accept(&g)==ST_TRADE_OK);
    g.current=ST_BOSS_REGULAS;assert(st_campaign_event(&g)==ST_EVENT_NONE);
    for(i=1u;i<=3u;i++){
        g.current=st_boss_dragonfly_target(i);
        assert(st_campaign_event(&g)==ST_EVENT_DRAGONFLY_CLUE);
        assert(st_campaign_accept(&g)==ST_TRADE_OK);
        assert(st_campaign_event(&g)==ST_EVENT_NONE);
    }
    arrive(ST_BOSS_ZALKON);assert(g.encounter.kind==ST_ENC_DRAGONFLY);
    assert(g.encounter.session.opponent.ship.hull==10u);
    for(i=0u;i<ST_SLOTS;i++)assert(g.encounter.session.opponent.ship.shield_strength[i]==350u);
    win();assert(g.dragonfly_status==5u && st_campaign_event(&g)==ST_EVENT_DRAGONFLY_REWARD);
    assert(st_campaign_accept(&g)==ST_TRADE_OK);
    assert(st_campaign_event(&g)==ST_EVENT_LIGHTNING_SHIELD);
    h=g;assert(st_campaign_accept(&g)==ST_TRADE_NO_SLOT && !memcmp(&g,&h,sizeof(g)));
    g.ship_type=2u;g.fuel=17u;
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.shield[0]==2 && g.shield_strength[0]==350u);
    assert(g.dragonfly_status==7u && st_campaign_event(&g)==ST_EVENT_NONE);
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&h,ram) && h.dragonfly_status==7u && h.shield[0]==2);
    puts("PASS: Space Monster damage, healing, reward, Dragonfly clues, boss loadouts, Lightning Shield, Scarab wormhole and hull upgrade, SRAM rollback");
    return 0;
}
