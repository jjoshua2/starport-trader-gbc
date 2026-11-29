/* Ship operating costs, v6-v8 migration and interrupted cartridge writes. */
#include "campaign_rules.h"
#include "career.h"
#include "crew.h"
#include "recovery.h"
#include "save_codec.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static STGame game,backup,restored;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];

static uint16_t reference_crc(uint16_t crc,const uint8_t *data,size_t size){
    size_t i;
    for(i=0;i<size;i++){
        uint8_t bit;
        crc^=(uint16_t)data[i]<<8;
        for(bit=0;bit<8u;bit++){
            uint16_t polynomial=crc&0x8000u ? 0x1021u : 0u;
            crc=(uint16_t)(crc<<1)^polynomial;
        }
    }
    return crc;
}

static void convert_slot_to_legacy(uint8_t index,uint8_t version){
    uint16_t crc;
    uint8_t *slot=ram+index*ST_SAVE_SLOT_BYTES;
    slot[4]=version;
    crc=reference_crc(0xffffu,slot+4u,8u);
    crc=reference_crc(crc,slot+ST_SAVE_HEADER_BYTES,ST_SAVE_CORE_BYTES);
    slot[12]=(uint8_t)crc;
    slot[13]=(uint8_t)(crc>>8);
    crc=reference_crc(0xffffu,ram+2u*ST_SAVE_SLOT_BYTES+index*ST_SAVE_SCORE_BYTES,ST_SAVE_SCORE_BYTES);
    if(version>=ST_SAVE_SERVICES_VERSION)
        crc=reference_crc(crc,ram+ST_SAVE_SERVICES_OFFSET+index*ST_SAVE_SERVICE_BYTES,ST_SAVE_SERVICE_BYTES);
    if(version>=ST_SAVE_CAMPAIGN_VERSION)
        crc=reference_crc(crc,ram+ST_SAVE_CAMPAIGNS_OFFSET+index*ST_SAVE_CAMPAIGN_BYTES,ST_SAVE_CAMPAIGN_BYTES);
    slot[14]=(uint8_t)crc;
    slot[15]=(uint8_t)(crc>>8);
}

static void test_preferences(void){
    uint16_t i;
    memset(ram,0xff,sizeof(ram));
    assert(st_save_load_preferences(ram)==0u);
    assert(!st_save_has_slots(ram));
    st_save_store_preferences(ram,ST_PREF_NO_MUSIC);
    st_save_store_preferences(ram,ST_PREF_REDUCED_MOTION|ST_PREF_MUTE);
    assert(st_save_load_preferences(ram)==(ST_PREF_REDUCED_MOTION|ST_PREF_MUTE));
    ram[ST_SAVE_PREFERENCES_OFFSET+ST_SAVE_PREFERENCES_BYTES+3u]^=1u;
    assert(st_save_load_preferences(ram)==ST_PREF_NO_MUSIC);
    for(i=0u;i<260u;i++){
        uint8_t flags=(i%2u) ? ST_PREF_MUTE : 0u;
        st_save_store_preferences(ram,flags);
        assert(st_save_load_preferences(ram)==flags);
    }
    st_save_store_slots(ram,&game);
    assert(st_save_load_slots(&restored,ram));
    assert(st_save_load_preferences(ram)==ST_PREF_MUTE);
}

static uint8_t reachable_world(void){
    uint8_t i;
    for(i=0;i<ST_SYSTEMS;i++){
        if(i!=game.current &&
           !st_is_wormhole_route(&game.galaxy,game.current,i) &&
           st_travel_distance(&game.galaxy.systems[game.current],&game.galaxy.systems[i])<=game.fuel)
            return i;
    }
    return game.current;
}

int main(void){
    STHighScores scores,rankings;
    STHighScore prior={"COMMANDER",ST_SCORE_RETIRED,2u,7u,20000L};
    uint32_t charges,prior_fees;
    uint8_t destination;

    assert(st_game_new(&game,44199UL,2u));
    st_scores_clear(&scores);
    assert(st_scores_insert(&scores,&prior)==0);
    st_save_store_profile_slots(ram,&game,&scores);
    convert_slot_to_legacy(0u,ST_SAVE_RANKINGS_VERSION);
    memset(ram+ST_SAVE_SERVICES_OFFSET,0xff,ST_SAVE_SERVICE_BYTES);
    assert(st_save_load_slots(&restored,ram) && restored.credits==game.credits);
    assert(!restored.services.crew_roles && !restored.services.escape_pod &&
           !restored.services.insurance && !restored.services.fees_paid);
    assert(st_save_load_scores_slots(&rankings,ram) && rankings.entries[0].worth==prior.worth);

    game.credits=100000UL;
    game.galaxy.systems[game.current].market.tech=7u;
    assert(st_game_purchase_ship(&game,4u)==ST_TRADE_OK); /* Bumblebee with a spare berth. */
    /* Include a pilot contract from the expanded preview in the v7 fixture. */
    game.services.crew_roles=1u<<ST_SKILL_PILOT;
    assert(st_recovery_buy_pod(&game)==ST_TRADE_OK);
    assert(st_recovery_toggle_insurance(&game)==ST_TRADE_OK);
    prior_fees=game.services.fees_paid;
    charges=st_game_next_service_cost(&game);
    assert(st_crew_wages(&game)>0u && st_recovery_premium(&game)>0u &&
           charges==st_crew_wages(&game)+st_recovery_premium(&game));
    game.debt=100u;
    game.credits=charges-1u;
    destination=reachable_world();
    assert(destination!=game.current);
    backup=game;
    assert(st_game_travel(&game,destination)==ST_TRAVEL_NO_FUNDS);
    assert(memcmp(&backup,&game,sizeof(game))==0);
    game.credits=charges+9u;
    assert(st_game_travel(&game,destination)==ST_TRADE_OK);
    assert(game.credits==0u && game.debt==101u);
    assert(game.services.fees_paid==prior_fees+charges && game.services.no_claim==1u);

    game.campaign.phases[ST_CAMPAIGN_SURVEY]=ST_CAMPAIGN_ACTIVE;
    game.campaign.phases[ST_CAMPAIGN_BASE_CONTRACTS]=ST_CAMPAIGN_ACTIVE;
    game.tracked_system=(uint8_t)(game.campaign.home+1u);
    game.beacon_arrival=1u;
    st_save_store_slots(ram,&game);
    assert(st_save_load_slots(&restored,ram));
    assert(restored.services.crew_roles==game.services.crew_roles &&
           restored.services.escape_pod && restored.services.insurance &&
           restored.services.no_claim==1u && restored.services.fees_paid==prior_fees+charges);
    assert(st_save_load_scores_slots(&rankings,ram) && rankings.entries[0].worth==prior.worth);
    assert(memcmp(&restored.campaign,&game.campaign,sizeof(game.campaign))==0);
    assert(restored.tracked_system==game.tracked_system && restored.beacon_arrival==1u);

    /* Either extension checksum participates in the same commit. */
    ram[ST_SAVE_CAMPAIGNS_OFFSET+ST_SAVE_CAMPAIGN_BYTES]^=1u;
    assert(st_save_load_slots(&restored,ram) && restored.credits==1000u);
    ram[ST_SAVE_CAMPAIGNS_OFFSET+ST_SAVE_CAMPAIGN_BYTES]^=1u;

    ram[ST_SAVE_EXPANSIONS_OFFSET+ST_SAVE_EXPANSION_BYTES]^=1u;
    assert(st_save_load_slots(&restored,ram) && restored.credits==1000u);
    ram[ST_SAVE_EXPANSIONS_OFFSET+ST_SAVE_EXPANSION_BYTES]^=1u;

    convert_slot_to_legacy(1u,ST_SAVE_CAMPAIGN_VERSION);
    assert(st_save_load_slots(&restored,ram) && st_campaign_valid(&restored));
    assert(restored.campaign.home==game.campaign.home && restored.campaign.phases[ST_CAMPAIGN_SURVEY]==ST_CAMPAIGN_ACTIVE);
    assert(restored.campaign.phases[ST_CAMPAIGN_BASE_CONTRACTS]==ST_CAMPAIGN_OFFER);
    assert(restored.tracked_system==game.tracked_system && restored.beacon_arrival==1u);

    convert_slot_to_legacy(1u,ST_SAVE_SERVICES_VERSION);
    assert(st_save_load_slots(&restored,ram) && st_campaign_valid(&restored));
    assert(restored.campaign.home==game.current && restored.campaign.phases[ST_CAMPAIGN_SURVEY]==ST_CAMPAIGN_OFFER);
    assert(!restored.tracked_system && !restored.beacon_arrival && !restored.services.crew_specialists);
    assert(restored.services.crew_roles==game.services.crew_roles && restored.services.fees_paid==game.services.fees_paid);

    ram[ST_SAVE_SERVICES_OFFSET+ST_SAVE_SERVICE_BYTES]^=1u;
    assert(st_save_load_slots(&restored,ram) && restored.credits==1000u && !restored.services.escape_pod);
    assert(st_save_load_scores_slots(&rankings,ram) && rankings.entries[0].worth==prior.worth);
    test_preferences();
    puts("PASS: v6-v8 migration, v9 campaign rollback, and independent cartridge preferences");
    return 0;
}
