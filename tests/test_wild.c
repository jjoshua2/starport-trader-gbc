/* Wild's passenger requirements, tailored Zeethibal, law enforcement and save. */
#include "campaign.h"
#include "crew.h"
#include "mercenary.h"
#include "save_codec.h"
#include "recovery.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g,backup,restored;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static void begin(void){
    assert(st_game_new_commander(&g,44199UL,2u,2u,3u,8u,7u));
    g.current=g.wild.location;
    assert(g.current<ST_SYSTEMS);
    g.credits=1000000UL;
    g.galaxy.systems[g.current].market.tech=7u;
    assert(st_game_purchase_ship(&g,4u)==ST_TRADE_OK);
    st_game_set_police_score(&g,-6);
}
static void take_wild(void){
    begin();
    assert(st_campaign_event(&g)==ST_EVENT_WILD_PICKUP);
    assert(st_game_buy_equipment(&g,ST_EQUIP_WEAPON,1u)==ST_TRADE_OK);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.wild.status==1u);
}
int main(void){
    uint8_t i,world;
    uint16_t bribe;
    uint32_t credits,expected;
    int32_t net;
    assert(st_game_new(&g,44199UL,2u));
    assert(st_campaign_wild_valid(&g));
    g.current=g.wild.location;
    assert(st_campaign_event(&g)==ST_EVENT_NONE);
    st_game_set_police_score(&g,-6);
    backup=g;
    assert(st_campaign_accept(&g)==ST_TRADE_NO_SLOT && !memcmp(&g,&backup,sizeof(g)));
    begin();backup=g;
    assert(st_campaign_accept(&g)==ST_TRADE_UNAVAILABLE && !memcmp(&g,&backup,sizeof(g)));
    take_wild();
    assert(st_crew_occupied_berths(&g)==1u);
    assert(st_game_purchase_ship(&g,ST_SHIP_GNAT)==ST_TRADE_NO_SLOT);
    assert(st_game_sell_equipment(&g,ST_EQUIP_WEAPON,0u)==ST_TRADE_OK);
    for(world=0u;world<ST_SYSTEMS;world++)if(world!=g.current)break;
    backup=g;
    assert(st_game_travel(&g,world)==ST_TRAVEL_WILD_UNARMED && !memcmp(&g,&backup,sizeof(g)));
    assert(st_campaign_event(&g)==ST_EVENT_WILD_LEAVE && st_campaign_accept(&g)==ST_TRADE_OK);
    assert(!g.wild.status && !st_crew_occupied_berths(&g));

    take_wild();st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&restored,ram) && restored.wild.status==1u);
    g.current=ST_EVENT_KRAVAT;
    assert(st_campaign_event(&g)==ST_EVENT_WILD_DELIVERY);
    assert(st_campaign_accept(&g)==ST_TRADE_OK && g.wild.status==2u && g.police_score==0);
    assert(st_mercenary_offer(&g)==ST_MERC_ZEETHIBAL);
    assert(st_mercenary_skill(&g,ST_MERC_ZEETHIBAL,ST_SKILL_PILOT)==10u);
    assert(st_mercenary_skill(&g,ST_MERC_ZEETHIBAL,ST_SKILL_FIGHTER)==8u);
    assert(st_mercenary_wage(&g,ST_MERC_ZEETHIBAL)==84u);
    assert(st_mercenary_hire(&g,ST_MERC_ZEETHIBAL)==ST_TRADE_OK);
    assert(st_game_effective_skill(&g,ST_SKILL_PILOT)==10u && st_crew_wages(&g)==84u);
    assert(st_campaign_wild_valid(&g) && st_crew_valid(&g));
    st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&restored,ram) && restored.wild.status==2u &&
           restored.mercenaries.aboard[0]==ST_MERC_ZEETHIBAL);
    ram[ST_SAVE_WILD_OFFSET+ST_SAVE_WILD_BYTES]^=1u;
    assert(st_save_load_slots(&restored,ram) && restored.wild.status==1u);

    take_wild();
    /* An ordinary neutral patrol detects the passenger even with no cargo. */
    for(i=0;i<ST_POLITICS;i++)if(st_politics[i].bribe)break;
    assert(i<ST_POLITICS);
    g.galaxy.systems[g.current].market.politics=i;
    g.encounter.active=1u;g.encounter.kind=ST_ENC_POLICE;
    g.encounter.session.hostile=0u;g.encounter.ticks_left=0u;
    net=st_game_ship_tradein(&g)+(int32_t)g.credits;
    expected=((uint32_t)net/(20UL*st_politics[i].bribe)+99UL)/100UL*200UL;
    if(expected<100UL)expected=100UL;
    if(expected>10000UL)expected=10000UL;
    bribe=st_game_encounter_bribe(&g);
    assert(bribe==expected);
    credits=g.credits;
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_BRIBE)==ST_ENC_OUTCOME_BRIBED);
    assert(g.wild.status==1u && g.credits==credits-bribe);
    g.encounter.active=1u;g.encounter.kind=ST_ENC_POLICE;
    g.encounter.session.hostile=0u;
    credits=g.credits;
    net=st_game_ship_tradein(&g)+(int32_t)credits;
    expected=(1UL+(((uint32_t)net*6UL/100UL)/500UL))*500UL;
    expected+=expected/20UL;
    assert(st_game_encounter_action(&g,ST_ENC_ACTION_INSPECT)==ST_ENC_OUTCOME_ARRESTED);
    assert(!g.wild.status && !g.encounter.active && g.days==30u && g.police_score==-5);
    assert(g.credits==credits-expected);
    take_wild();g.services.escape_pod=1u;g.hull=0u;
    assert(st_recovery_on_loss(&g) && !g.wild.status && g.police_score==-10);
    puts("PASS: Wild transport, berth/weapon gates, original Zeethibal skills, patrol bribe and arrest, save/recovery");
    return 0;
}
