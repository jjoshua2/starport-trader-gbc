/* Targeted cross-quest and persistence fixtures. SPDX-License-Identifier: GPL-2.0-or-later.
 * Unlike the long-career bots, these set up money, location and damage to
 * isolate rare interactions. Quest acceptance, rewards, crew, recovery and
 * save/restore are the real production operations.
 */
#include "game.h"
#include "campaign.h"
#include "cargo_quests.h"
#include "crew.h"
#include "mercenary.h"
#include "experiment.h"
#include "boss_quests.h"
#include "recovery.h"
#include "save_codec.h"
#include "career.h"
#include "news.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { MEDICINE=13, ARTIFACT=14, ARTIFACT_DEST=15 };
static STGame g,initial,old,restored;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static uint8_t saved_ram[ST_SAVE_RAM_BANK_BYTES];

static void port(uint8_t world){
    assert(world<ST_SYSTEMS && !g.encounter.active);
    g.current=world;st_game_mark_visited(&g,world);st_game_quotes(&g);
}
static void take(uint8_t world,uint8_t event){
    port(world);
    assert(st_campaign_event(&g)==event);
    assert(st_campaign_accept(&g)==ST_TRADE_OK);
}
static void checkpoint(void){
    st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&restored,ram));
    assert(!memcmp(&restored,&g,sizeof(g)));
}
static void init(uint32_t seed,uint8_t d){
    unsigned i;
    assert(st_game_new(&g,seed,d));
    memset(ram,0,sizeof(ram));
    g.credits=1000000UL; /* explicit established-career fixture */
    for(i=0;i<ST_SYSTEMS;i++)if(g.galaxy.systems[i].market.tech>=6u)break;
    assert(i<ST_SYSTEMS);
    port((uint8_t)i);
    assert(st_game_purchase_ship(&g,7u)==ST_TRADE_OK); /* Grasshopper: two passenger berths */
    assert(st_recovery_buy_pod(&g)==ST_TRADE_OK);
    assert(st_recovery_toggle_insurance(&g)==ST_TRADE_OK);
}
static void start_with_artifact(void){
    uint32_t seed;
    for(seed=90100u;seed<90120u;seed++){
        init(seed,2u);
        if(g.campaign.locations[ARTIFACT]<ST_SYSTEMS)return;
    }
    assert(!"no artifact fixture in seed range");
}
static void test_passengers_and_cargo(void){
    uint8_t medicine,artifact_dest,hire,ship;
    uint32_t credits;
    int32_t payout;
    start_with_artifact();
    medicine=g.campaign.locations[MEDICINE];
    artifact_dest=g.campaign.locations[ARTIFACT_DEST];
    take(medicine,ST_EVENT_MEDICINE_PICKUP);
    take(g.campaign.locations[ARTIFACT],ST_EVENT_ARTIFACT_PICKUP);
    take(g.campaign_extra.jarek_location,ST_EVENT_JAREK_PICKUP);
    take(g.cargo_quests.locations[ST_TRIBBLE_OFFER],ST_EVENT_TRIBBLE_BUY);
    assert(st_campaign_open_quests(&g)==4u);
    port(g.monster_offer);old=g;
    assert(st_campaign_event(&g)==ST_EVENT_NONE);
    assert(st_campaign_accept(&g)==ST_TRADE_UNAVAILABLE && !memcmp(&g,&old,sizeof(g)));
    /* Hire a named mercenary into the last free berth, while the four
     * quests remain open. The fifth quest is still blocked after a reload. */
    port(g.mercenaries.home[0]);hire=st_mercenary_offer(&g);
    assert(hire && st_mercenary_hire(&g,hire)==ST_TRADE_OK);
    assert(st_crew_occupied_berths(&g)==2u);
    port(g.monster_offer);checkpoint();
    assert(st_campaign_event(&restored)==ST_EVENT_NONE);
    /* A downgrade to the Bumblebee must refuse the over-capacity roster.
     * The port fixture deliberately selects an eligible high-tech market. */
    for(hire=0;hire<ST_SYSTEMS;hire++)if(g.galaxy.systems[hire].market.tech>=6u)break;
    assert(hire<ST_SYSTEMS);port(hire);old=g;
    assert(st_game_purchase_ship(&g,4u)==ST_TRADE_NO_SLOT && !memcmp(&g,&old,sizeof(g)));
    /* Explicit mixed cargo fixture, legal quantity with 10 reserved bays. */
    g.cargo[ST_GOOD_WATER]=2u;g.cost_basis[ST_GOOD_WATER]=20u;
    g.cargo[ST_GOOD_BLASTERS]=1u;g.cost_basis[ST_GOOD_BLASTERS]=100u;
    g.cargo[ST_GOOD_CRYSTALS]=1u;g.cost_basis[ST_GOOD_CRYSTALS]=200u;
    st_game_set_police_score(&g,-6);
    checkpoint();initial=g;memcpy(saved_ram,ram,sizeof(ram));
    ship=g.ship_type;
    /* Palm Encounter.c Arrested: confiscates contraband and antidote,
     * removes Jarek and mercenaries; an affordable fine does not sell
     * the ship, artifact or tribbles. */
    st_campaign_wild_arrest(&g);
    assert(g.ship_type==ship && g.days==initial.days+30u);
    assert(g.campaign.medicine==2u && g.campaign.locations[MEDICINE]==ST_EVENT_NO_LOCATION);
    assert(g.campaign.artifact && g.campaign.locations[ARTIFACT_DEST]==artifact_dest);
    assert(!g.campaign_extra.jarek && !st_mercenary_count(&g));
    assert(st_tribbles(&g)==1u && g.services.escape_pod && !g.services.insurance);
    assert(g.cargo[ST_GOOD_WATER]==2u && g.cost_basis[ST_GOOD_WATER]==20u);
    assert(!g.cargo[ST_GOOD_BLASTERS] && !g.cost_basis[ST_GOOD_BLASTERS]);
    assert(!g.cargo[ST_GOOD_CRYSTALS] && !g.cost_basis[ST_GOOD_CRYSTALS]);
    assert(g.police_score==-5 && st_campaign_open_quests(&g)==2u);
    checkpoint();
    /* A completed artifact reward must saturate rather than wrap, and the
     * claimed event cannot pay a second time, including after reload. */
    g.credits=ST_MAX_CREDITS-1u;
    take(artifact_dest,ST_EVENT_ARTIFACT_DELIVERY);
    assert(g.credits==ST_MAX_CREDITS && !g.campaign.artifact);
    checkpoint();old=g;
    assert(st_campaign_accept(&g)==ST_TRADE_UNAVAILABLE && !memcmp(&g,&old,sizeof(g)));

    /* Start from exactly the same pre-arrest checkpoint. EscapeWithPod
     * instead loses cargo/artifact/tribbles and allows an antidote retry. */
    memcpy(ram,saved_ram,sizeof(ram));assert(st_save_load_slots(&g,ram));
    assert(!memcmp(&g,&initial,sizeof(g)));
    g.hull=0u;credits=g.credits;payout=st_recovery_ship_value(&g);
    assert(payout>0 && st_recovery_on_loss(&g));
    assert(g.days==initial.days+3u && g.ship_type==0u && g.credits==credits+(uint32_t)payout-500u);
    assert(!g.campaign.medicine && g.campaign.locations[MEDICINE]==medicine);
    assert(!g.campaign.artifact && !g.campaign_extra.jarek && !st_tribbles(&g));
    assert(!st_mercenary_count(&g) && !st_game_hold(&g) && !g.services.escape_pod && !g.services.insurance);
    assert(st_campaign_open_quests(&g)==0u);
    checkpoint();
    /* Medicine is retryable only once a lawful captain returns. */
    st_game_set_police_score(&g,0);take(medicine,ST_EVENT_MEDICINE_PICKUP);
    assert(g.campaign.medicine==1u && !st_game_cargo_bays(&g));
    checkpoint();
}
static void test_two_deadlines(void){
    uint8_t i;
    init(90213u,2u);
    take(g.campaign_extra.invasion_location,ST_EVENT_INVASION_WARNING);
    take(g.experiment_offer,ST_EVENT_EXPERIMENT_OFFER);
    take(g.campaign.locations[MEDICINE],ST_EVENT_MEDICINE_PICKUP);
    take(g.campaign_extra.jarek_location,ST_EVENT_JAREK_PICKUP);
    assert(st_campaign_open_quests(&g)==4u);
    /* Advance to three days before both deadlines using the production
     * time helpers. Offsets simulate quests accepted on different days. */
    for(i=0;i<4u;i++)st_campaign_advance(&g);
    st_experiment_advance(&g,8u);
    g.days=8u;
    assert(g.campaign_extra.invasion==5u && g.experiment_status==9u);
    checkpoint();initial=g;
    g.hull=0u;
    assert(st_recovery_on_loss(&g));
    assert(g.days==11u && g.campaign_extra.invasion==ST_INVASION_FAILED);
    assert(g.experiment_status==ST_EX_FAILED && g.rip_probability==ST_EX_RIP_INITIAL);
    assert(g.galaxy.systems[ST_EVENT_GEMULON].market.tech==0u);
    assert(!g.campaign.medicine && !g.campaign_extra.jarek);
    checkpoint();
    /* Corrupt the newest copy; both deadlines and passengers must roll
     * back together, not restore mixed quest state. */
    {uint32_t a,b;unsigned newest;
     assert(st_save_slot_valid(ram,&a) && st_save_slot_valid(ram+ST_SAVE_SLOT_BYTES,&b));
     newest=(int32_t)(b-a)>0;
     ram[ST_SAVE_FIELD_OFFSET(newest,campaign_extra)]^=1u;
     assert(st_save_load_slots(&restored,ram) && !memcmp(&restored,&initial,sizeof(initial)));
    }
}
static void test_cargo_boundaries(void){
    uint32_t credits;
    init(90101u,2u);
    take(g.cargo_quests.locations[ST_TRIBBLE_OFFER],ST_EVENT_TRIBBLE_BUY);
    st_tribbles_set(&g,70000u); /* explicit large-population fixture */
    g.cargo[ST_GOOD_FOOD]=1u;g.cost_basis[ST_GOOD_FOOD]=100u;
    st_cargo_quests_depart(&g);checkpoint();
    st_cargo_quests_arrive(&g);st_cargo_quests_arrive(&restored);
    assert(!memcmp(&g,&restored,sizeof(g)));
    assert(st_tribbles(&g)>70000UL && st_tribbles(&g)<=ST_TRIBBLE_MAX);
    assert(!g.cargo[ST_GOOD_FOOD] && !g.cost_basis[ST_GOOD_FOOD]);
    old=g;st_cargo_quests_arrive(&g);assert(!memcmp(&g,&old,sizeof(g)));
    g.credits=ST_MAX_CREDITS-1u;
    take(g.cargo_quests.locations[ST_TRIBBLE_FIRST_BUYER],ST_EVENT_TRIBBLE_SELL);
    assert(g.credits==ST_MAX_CREDITS && !st_tribbles(&g));checkpoint();

    init(90101u,2u);port(g.cargo_quests.locations[ST_REACTOR_OFFER]);
    st_game_set_police_score(&g,-6);g.reputation=40u;
    assert(st_campaign_event(&g)==ST_EVENT_REACTOR_PICKUP);
    assert(st_campaign_accept(&g)==ST_TRADE_OK);
    /* Advance reactor at normal arrival cadence and verify warning, capacity,
     * and no accidental tick across save/load. */
    for(credits=2u;credits<20u;credits++){
        st_cargo_quests_depart(&g);checkpoint();st_cargo_quests_arrive(&g);
        assert(g.cargo_quests.reactor==credits);
        if(credits==16u || credits==18u)assert(g.cargo_quests.notice==ST_CARGO_NOTICE_DANGER);
        assert(st_reactor_bays(&g)==15u-(credits-1u)/2u);
    }
    st_cargo_quests_depart(&g);checkpoint();
    st_cargo_quests_arrive(&g);
    assert(!g.game_over && !g.cargo_quests.reactor && g.ship_type==0u);
    assert(g.cargo_quests.notice==ST_CARGO_NOTICE_MELTDOWN && !g.services.escape_pod);
    checkpoint();
}
/* Independent bitwise CRC, to exercise structural validation on otherwise
 * checksum-correct malformed records rather than merely CRC rejection. */
static void reseal(uint8_t *s){
    size_t i;
    uint16_t crc=0xffffu;
    unsigned bit;
    for(i=4u;i<ST_SAVE_SLOT_BYTES;i++){
        if(i==12u || i==13u)continue;
        crc^=(uint16_t)s[i]<<8;
        for(bit=0;bit<8;bit++)crc=(uint16_t)((crc<<1)^((crc&0x8000u)?0x1021u:0u));
    }
    s[12]=(uint8_t)crc;s[13]=(uint8_t)(crc>>8);
    assert(st_save_slot_valid(s,0));
}
static void test_profile_boundaries(void){
    STProfileProgress p;
    STLegacyEntry e;
    STHighScores scores;
    size_t progress=ST_SAVE_PROGRESS_OFFSET(0),legacy=ST_SAVE_LEGACY_OFFSET(1);
    init(90101u,2u);
    st_scores_clear(&scores);checkpoint();
    memcpy(saved_ram,ram,sizeof(ram));
    ram[progress+6u]=ST_LEGACY_ENTRIES+1u;reseal(ram);
    assert(!st_save_load_progress_slots(&p,ram) && !p.completed && !p.legacy_count);
    memcpy(ram,saved_ram,sizeof(ram));ram[progress+4u]=1u;reseal(ram);
    assert(!st_save_load_progress_slots(&p,ram) && !p.moon_victories);
    memcpy(ram,saved_ram,sizeof(ram));
    /* The lifetime counter saturates across careers; a real finished result
     * still produces a valid archive entry at the maximum sequence. */
    ram[progress]=ram[progress+1u]=255u;reseal(ram);
    g.hull=0u;g.game_over=ST_CAREER_PENDING_DEFEAT;
    assert(st_career_finish(&g,&scores,ST_CAREER_DEFEAT));
    st_save_store_profile_slots(ram,&g,&scores);
    assert(st_save_load_progress_slots(&p,ram) && p.completed==UINT16_MAX && p.legacy_count==1u);
    assert(st_save_load_legacy_entry(&e,ram,0u) && e.career_sequence==UINT16_MAX);
    memcpy(saved_ram,ram,sizeof(ram));
    ram[legacy+26u]=ram[legacy+27u]=0u;reseal(ram+ST_SAVE_SLOT_BYTES);
    assert(!st_save_load_legacy_entry(&e,ram,0u) && !e.name[0]);
    memcpy(ram,saved_ram,sizeof(ram));ram[legacy+21u]|=0xc0u;reseal(ram+ST_SAVE_SLOT_BYTES);
    assert(!st_save_load_legacy_entry(&e,ram,0u) && !e.name[0]);
}
static void expect_confirmation(uint8_t action,uint8_t expected){
    old=g;
    assert((st_game_encounter_needs_confirmation(&g,action)!=0u)==expected);
    assert(!memcmp(&g,&old,sizeof(g)));
}
static void test_confirmation(void){
    STEncounterSession *s;
    static const uint8_t patrols[]={ST_ENC_POLICE,ST_ENC_CUSTOMS};
    uint8_t i;
    init(90101u,2u);
    expect_confirmation(ST_ENC_ACTION_ATTACK,0u);
    g.encounter.active=1u;g.encounter.kind=ST_ENC_POLICE;s=&g.encounter.session;
    s->phase=ST_ENC_ACTIVE;
    expect_confirmation(ST_ENC_ACTION_ATTACK,1u);
    expect_confirmation(ST_ENC_ACTION_FLEE,1u);
    expect_confirmation(ST_ENC_ACTION_INSPECT,0u);
    g.cargo[ST_GOOD_BLASTERS]=1u;
    expect_confirmation(ST_ENC_ACTION_INSPECT,1u);
    expect_confirmation(ST_ENC_ACTION_FLEE,0u);
    g.cargo[ST_GOOD_BLASTERS]=0u;g.cargo[ST_GOOD_CRYSTALS]=1u;
    expect_confirmation(ST_ENC_ACTION_INSPECT,1u);
    s->police_pass=1u;
    expect_confirmation(ST_ENC_ACTION_INSPECT,0u);
    expect_confirmation(ST_ENC_ACTION_IGNORE,0u);
    s->police_pass=0u;g.cargo[ST_GOOD_CRYSTALS]=0u;
    g.wild.status=1u;
    expect_confirmation(ST_ENC_ACTION_INSPECT,1u);
    expect_confirmation(ST_ENC_ACTION_FLEE,0u);
    g.wild.status=2u;
    expect_confirmation(ST_ENC_ACTION_INSPECT,0u);
    g.wild.status=0u;g.cargo_quests.reactor=1u;
    expect_confirmation(ST_ENC_ACTION_INSPECT,1u);
    expect_confirmation(ST_ENC_ACTION_FLEE,0u);
    g.cargo_quests.reactor=ST_REACTOR_MELTDOWN;
    expect_confirmation(ST_ENC_ACTION_INSPECT,1u);
    g.cargo_quests.reactor=ST_REACTOR_REWARD;
    expect_confirmation(ST_ENC_ACTION_INSPECT,0u);
    g.cargo_quests.reactor=0u;s->police_pass=1u;
    expect_confirmation(ST_ENC_ACTION_FLEE,0u);

    /* Neutral customs always take the crystals. Wild or the reactor also
     * triggers arrest, even at a police score that precludes combat yield. */
    g.encounter.kind=ST_ENC_CUSTOMS;s->police_pass=0u;
    g.cargo[ST_GOOD_CRYSTALS]=1u;
    expect_confirmation(ST_ENC_ACTION_FLEE,1u);
    expect_confirmation(ST_ENC_ACTION_YIELD,1u);
    g.police_score=-70;g.wild.status=1u;
    expect_confirmation(ST_ENC_ACTION_YIELD,1u);
    g.wild.status=0u;g.cargo_quests.reactor=1u;
    expect_confirmation(ST_ENC_ACTION_YIELD,1u);
    g.cargo_quests.reactor=0u;g.cargo[ST_GOOD_CRYSTALS]=0u;
    s->hostile=1u;
    expect_confirmation(ST_ENC_ACTION_FLEE,0u);
    for(i=0u;i<2u;i++){
        g.encounter.kind=patrols[i];
        g.police_score=-70;
        expect_confirmation(ST_ENC_ACTION_YIELD,0u);
        g.police_score=-69;
        expect_confirmation(ST_ENC_ACTION_YIELD,1u);
        s->opponent_fleeing=1u;
        expect_confirmation(ST_ENC_ACTION_YIELD,0u);
        s->opponent_fleeing=0u;
    }
    g.police_score=0;g.encounter.kind=ST_ENC_MANTIS;
    expect_confirmation(ST_ENC_ACTION_GIVE_ARTIFACT,0u);
    g.campaign.artifact=1u;
    expect_confirmation(ST_ENC_ACTION_GIVE_ARTIFACT,1u);
    g.campaign.artifact=0u;g.encounter.kind=ST_ENC_PIRATE;
    expect_confirmation(ST_ENC_ACTION_SURRENDER,1u);
    g.cargo[ST_GOOD_WATER]=1u;
    expect_confirmation(ST_ENC_ACTION_SURRENDER,1u);
    s->opponent_fleeing=1u;expect_confirmation(ST_ENC_ACTION_SURRENDER,0u);
    s->opponent_fleeing=0u;
    g.encounter.kind=ST_ENC_AHAB;s->hostile=0u;
    expect_confirmation(ST_ENC_ACTION_MEET,1u);
    expect_confirmation(ST_ENC_ACTION_ATTACK,1u);
    s->hostile=1u;expect_confirmation(ST_ENC_ACTION_ATTACK,0u);
    s->phase=ST_ENC_WON;expect_confirmation(ST_ENC_ACTION_ATTACK,0u);
    assert(st_game_effective_skill(&g,255u)==1u);
}
#ifndef ST_QUEST_SCAN_REFERENCE
static void test_timed_quest_scan(void){
    memset(&g,0,sizeof(g));
    memset(g.campaign.locations,ST_EVENT_NO_LOCATION,sizeof(g.campaign.locations));
    memset(g.cargo_quests.locations,ST_EVENT_NO_LOCATION,sizeof(g.cargo_quests.locations));
    g.current=1u;
    g.campaign_extra.jarek_location=g.campaign_extra.invasion_location=g.wild.location=ST_EVENT_NO_LOCATION;
    g.lottery_location=g.monster_offer=g.dragonfly_offer=g.scarab_offer=g.scarab_exit=ST_EVENT_NO_LOCATION;
    /* 69^2+8^2=4825 is below the threshold. Worlds 2 and 3
     * both round to 70 (4901 and 4842); the earlier world must win. */
    g.galaxy.systems[2].x=70u;g.galaxy.systems[2].y=1u;
    g.galaxy.systems[3].x=69u;g.galaxy.systems[3].y=9u;
    g.galaxy.systems[4].x=69u;g.galaxy.systems[4].y=8u;
    assert(st_quest_nearest_unused(&g,0u,ST_QUEST_SCAN_CAMPAIGN)==2u);
    g.current=2u;
    assert(st_quest_nearest_unused(&g,0u,ST_QUEST_SCAN_CAMPAIGN)==3u);
    g.current=1u;g.campaign.locations[0]=2u;
    assert(st_quest_nearest_unused(&g,0u,ST_QUEST_SCAN_CAMPAIGN)==3u);
    g.campaign.locations[0]=ST_EVENT_NO_LOCATION;g.campaign_extra.jarek_location=2u;
    assert(st_quest_nearest_unused(&g,0u,ST_QUEST_SCAN_CAMPAIGN)==2u);
    assert(st_quest_nearest_unused(&g,0u,ST_QUEST_SCAN_CARGO)==3u);
    g.campaign_extra.jarek_location=ST_EVENT_NO_LOCATION;g.cargo_quests.locations[0]=2u;
    assert(st_quest_nearest_unused(&g,0u,ST_QUEST_SCAN_CARGO)==3u);
    g.cargo_quests.locations[0]=ST_EVENT_NO_LOCATION;g.scarab_exit=2u;
    assert(st_quest_nearest_unused(&g,0u,ST_QUEST_SCAN_CARGO)==2u);
    assert(st_quest_nearest_unused(&g,0u,ST_QUEST_SCAN_EXPERIMENT)==3u);
    g.monster_offer=3u;
    assert(st_quest_nearest_unused(&g,0u,ST_QUEST_SCAN_EXPERIMENT)==ST_EVENT_NO_LOCATION);
    /* Absent/out-of-range reservation indices never index the scratch map. */
    g.monster_offer=254u;g.scarab_exit=255u;
    assert(st_quest_nearest_unused(&g,0u,ST_QUEST_SCAN_EXPERIMENT)==2u);
    assert(st_quest_nearest_unused(&g,ST_SYSTEMS,ST_QUEST_SCAN_EXPERIMENT)==ST_EVENT_NO_LOCATION);
}
#endif
int main(void){
#ifndef ST_QUEST_SCAN_REFERENCE
    test_timed_quest_scan();
#endif
    test_passengers_and_cargo();test_two_deadlines();test_cargo_boundaries();
    test_profile_boundaries();test_confirmation();
    puts("PASS: overlapping quests, arrest/rescue, simultaneous deadlines, cargo extremes, profile validation and confirmations");
    return 0;
}
