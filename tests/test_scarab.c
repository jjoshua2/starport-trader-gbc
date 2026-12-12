/* Scarab wormhole route, original vulnerability, current-hull upgrade and saves. */
#include "boss_quests.h"
#include "experiment.h"
#include "campaign.h"
#include "news.h"
#include "recovery.h"
#include "cargo_quests.h"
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
static void test_quest_roundtrip(void){
    start();g.dragonfly_status=1u;g.dragonfly_offer=ST_EVENT_NO_LOCATION;
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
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
/* Find the seed for a forced first rip using the same public RNG and
 * advance operations. Exercise the real travel path once per case; no
 * magic seed dependence or thousands of expensive market restocks. */
static void force_rip(uint8_t from,uint8_t requested,uint8_t actual){
    uint32_t seed;
    g.current=from;
    g.experiment_status=ST_EX_FAILED-1u;
    g.experiment_offer=ST_EVENT_NO_LOCATION;
    g.rip_probability=0u;
    old=g;
    for(seed=1u;seed<=4096u;seed++){
        loaded=old;
        loaded.galaxy.rng_state=seed*2654435761UL;
        st_experiment_advance(&loaded,1u);
        if(st_experiment_redirect(&loaded,requested)==actual)break;
    }
    assert(seed<=4096u);
    g=old;g.galaxy.rng_state=seed*2654435761UL;
    assert(st_game_travel(&g,requested)==ST_TRADE_OK);
    assert(g.current==actual && (g.experiment_news&ST_EX_NEWS_RIP));
}
static void test_redirected_scarab(void){
    uint8_t i,j,from,requested,exit,source;
    start();take();exit=g.scarab_exit;
    for(i=0u;i<ST_WORMHOLES;i++)if(g.galaxy.wormholes[i]==exit)break;
    assert(i<ST_WORMHOLES);
    source=g.galaxy.wormholes[(i+ST_WORMHOLES-1u)%ST_WORMHOLES];
    /* A different wormhole voyage is redirected to Scarab's exit. */
    from=g.galaxy.wormholes[(i+1u)%ST_WORMHOLES];
    requested=g.galaxy.wormholes[(i+2u)%ST_WORMHOLES];
    assert(requested!=exit && st_is_wormhole_route(&g.galaxy,from,requested));
    g.fuel=0u;force_rip(from,requested,exit);
    assert(g.encounter.active && g.encounter.kind==ST_ENC_SCARAB &&
           g.encounter.ticks_left==ST_ROUTE_ROLLS-1u);
    /* A real wormhole aimed at the exit but redirected away cannot
     * trigger Scarab merely because that was the intended target. */
    start();take();assert(g.scarab_exit==exit);
    g.fuel=0u;force_rip(source,exit,requested);
    assert(g.encounter.kind!=ST_ENC_SCARAB);
    /* A normal fuel-burning voyage can also rip to the exit, but it
     * must not gain the special wormhole-arrival encounter flag. */
    start();take();assert(g.scarab_exit==exit);
    from=ST_SYSTEMS;requested=ST_SYSTEMS;
    for(i=0u;i<ST_SYSTEMS && from==ST_SYSTEMS;i++)
        for(j=0u;j<ST_SYSTEMS;j++)
            if(i!=j && j!=exit && !st_is_wormhole_route(&g.galaxy,i,j) &&
               st_travel_distance(&g.galaxy.systems[i],&g.galaxy.systems[j])<=g.fuel){
                from=i;requested=j;break;
            }
    assert(from<ST_SYSTEMS && requested<ST_SYSTEMS);
    force_rip(from,requested,exit);
    assert(g.encounter.kind!=ST_ENC_SCARAB);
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
    test_quest_roundtrip();
    test_redirected_scarab();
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
    /* Palm DoWarp treats a portable singularity as a wormhole arrival,
     * even when the origin is not the actual wormhole entrance. */
    old=g;
    for(i=0u;i<ST_SYSTEMS;i++)if(i!=dest && i!=source)break;
    assert(i<ST_SYSTEMS && !st_is_wormhole_route(&g.galaxy,i,dest));
    g.current=i;g.experiment_status=ST_EX_READY;
    assert(st_game_singularity(&g,dest)==ST_TRADE_OK);
    assert(g.encounter.active && g.encounter.kind==ST_ENC_SCARAB);
    g=old;
    g.current=source;g.fuel=0u;
    assert(st_game_travel(&g,dest)==ST_TRADE_OK);
    assert(g.encounter.active && g.encounter.kind==ST_ENC_SCARAB &&
           g.encounter.ticks_left==ST_ROUTE_ROLLS-1u);
    assert(g.encounter.session.opponent.ship.hull==400u);
    assert(g.encounter.session.opponent.ship.weapon[0]==2 && g.encounter.session.opponent.ship.weapon[1]==2);
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram) && loaded.encounter.kind==ST_ENC_SCARAB);
    g=loaded;
    /* Scarab has the original pirate-style surrender action. Ransom
     * does not grant victory, reputation, bounty or destroy the quest. */
    old=g;
    {uint8_t actions[4],selected=0u,n;uint16_t ransom;
     g.encounter.ticks_left=0u;
     assert(st_game_encounter_can_surrender(&g));
     n=st_game_encounter_options(&g,actions,&selected);
     assert(n==3u && actions[2]==ST_ENC_ACTION_SURRENDER);
     ransom=st_game_encounter_blackmail(&g);credits=g.credits;
     g.encounter.arrival_pending=0u;
     assert(st_game_encounter_action(&g,ST_ENC_ACTION_SURRENDER)==ST_ENC_OUTCOME_BLACKMAIL);
     assert(!g.encounter.active && g.scarab_status==ST_SCARAB_HUNT && g.reputation==old.reputation);
     assert(g.credits==credits-ransom);
    }
    g=old;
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
    st_save_store_slots(ram,&g);ram[ST_SAVE_FIELD_OFFSET(1u,scarab_offer)]^=1u;
    assert(st_save_load_slots(&g,ram) && g.scarab_status==ST_SCARAB_UPGRADED);
    /* Insurance values the actual lost ship, including its hull cap.
     * A reactor can destroy it while still above the base maximum. */
    old=g;
    for(i=0u;i<3u;i++){
        g=old;
        g.services.escape_pod=g.services.insurance=1u;
        g.hull=i==0u?150u:i==1u?80u:0u;
        tradein=st_recovery_ship_value(&g);
        credits=g.credits;
        if(i<2u){
            g.cargo_quests.locations[ST_REACTOR_OFFER]=ST_EVENT_NO_LOCATION;
            g.cargo_quests.reactor=ST_REACTOR_MELTDOWN;
            assert(st_recovery_on_meltdown(&g));
        }else assert(st_recovery_on_loss(&g));
        assert(g.credits==credits+(uint32_t)tradein-500u);
        assert(g.ship_type==0u && g.scarab_status==ST_SCARAB_SPENT);
        assert(g.hull==st_shiptypes[0].hull_strength && !g.services.escape_pod);
        memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
        assert(st_save_load_slots(&loaded,ram) && loaded.credits==g.credits);
        assert(loaded.scarab_status==ST_SCARAB_SPENT);
    }
    g=old;g.hull=0u;g.services.escape_pod=1u;
    assert(st_recovery_on_loss(&g) && g.scarab_status==ST_SCARAB_SPENT);
    assert(g.hull==st_game_hull_max(&g));
    puts("PASS: Scarab collision-safe placement, wormhole encounter, laser vulnerability, permanent-on-current-hull upgrade, repair, replacement and SRAM");
    return 0;
}
