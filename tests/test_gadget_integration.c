/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "game.h"
#include "save_codec.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static STGame game,restored;
static volatile uint8_t ram[ST_SAVE_RAM_BANK_BYTES];

static void test_duplicate_purchases(void){
    uint8_t item;
    uint32_t credits;
    assert(st_game_new(&game,71822u,ST_ENC_NORMAL));
    game.credits=1000000u;
    game.galaxy.systems[game.current].market.tech=7u;
    assert(st_game_purchase_ship(&game,7u)==ST_TRADE_OK);
    for(item=ST_GADGET_AUTO_REPAIR;item<=ST_GADGET_CLOAKING;item++){
        assert(st_game_buy_equipment(&game,ST_EQUIP_GADGET,item)==ST_TRADE_OK);
        credits=game.credits;
        assert(st_game_buy_equipment(&game,ST_EQUIP_GADGET,item)==ST_TRADE_UNAVAILABLE);
        assert(game.credits==credits && game.gadget[1]<0 && game.gadget[2]<0);
        assert(st_game_sell_equipment(&game,ST_EQUIP_GADGET,0u)==ST_TRADE_OK);
    }
    assert(st_game_buy_equipment(&game,ST_EQUIP_GADGET,ST_GADGET_EXTRA_BAYS)==ST_TRADE_OK);
    assert(st_game_buy_equipment(&game,ST_EQUIP_GADGET,ST_GADGET_EXTRA_BAYS)==ST_TRADE_OK);
    assert(st_game_cargo_bays(&game)==st_shiptypes[game.ship_type].cargo_bays+10u);
}

static void test_gadget_skills(void){
    assert(st_game_new_commander(&game,71822u,ST_ENC_IMPOSSIBLE,1u,5u,9u,5u));
    assert(st_game_effective_skill(&game,ST_SKILL_PILOT)==1u);
    game.credits=1000000u;
    game.galaxy.systems[game.current].market.tech=7u;
    assert(st_game_purchase_ship(&game,7u)==ST_TRADE_OK);
    assert(st_game_buy_equipment(&game,ST_EQUIP_GADGET,ST_GADGET_NAVIGATING)==ST_TRADE_OK);
    /* The boost applies before the Impossible penalty and floor. */
    assert(st_game_effective_skill(&game,ST_SKILL_PILOT)==3u);
    assert(st_game_buy_equipment(&game,ST_EQUIP_GADGET,ST_GADGET_CLOAKING)==ST_TRADE_OK);
    assert(st_game_effective_skill(&game,ST_SKILL_PILOT)==5u);
    assert(st_game_buy_equipment(&game,ST_EQUIP_GADGET,ST_GADGET_TARGETING)==ST_TRADE_OK);
    assert(st_game_effective_skill(&game,ST_SKILL_FIGHTER)==7u);
    assert(st_game_sell_equipment(&game,ST_EQUIP_GADGET,1u)==ST_TRADE_OK);
    assert(st_game_buy_equipment(&game,ST_EQUIP_GADGET,ST_GADGET_AUTO_REPAIR)==ST_TRADE_OK);
    assert(st_game_effective_skill(&game,ST_SKILL_ENGINEER)==7u);
    assert(game.trader_skill==8u && st_game_effective_skill(&game,ST_SKILL_TRADER)==8u);
}

static void test_older_encounter_snapshot(void){
    STEncounterSession *contact;
    assert(st_game_new(&game,71822u,ST_ENC_NORMAL));
    game.credits=1000000u;
    game.galaxy.systems[game.current].market.tech=7u;
    assert(st_game_purchase_ship(&game,7u)==ST_TRADE_OK);
    assert(st_game_buy_equipment(&game,ST_EQUIP_GADGET,ST_GADGET_NAVIGATING)==ST_TRADE_OK);
    assert(st_game_buy_equipment(&game,ST_EQUIP_GADGET,ST_GADGET_TARGETING)==ST_TRADE_OK);
    assert(st_game_buy_equipment(&game,ST_EQUIP_GADGET,ST_GADGET_AUTO_REPAIR)==ST_TRADE_OK);
    assert(st_game_encounter_next(&game)==0u);

    /* This active battle uses the base-skill values that older ROMs saved. */
    game.encounter.active=1u;
    game.encounter.kind=ST_ENC_PIRATE;
    contact=&game.encounter.session;
    contact->hostile=1u;
    contact->difficulty=ST_ENC_NORMAL;
    contact->player.ship_type=game.ship_type;
    contact->player.ship_size=st_shiptypes[game.ship_type].size;
    contact->player.hull=contact->player.max_hull=game.hull;
    contact->player.pilot=contact->player.fighter=contact->player.engineer=5u;
    memset(contact->player.weapon,-1,sizeof(contact->player.weapon));
    memset(contact->player.shield,-1,sizeof(contact->player.shield));
    contact->player.weapon[0]=0u;
    contact->opponent.kind=ST_ENC_PIRATE;
    contact->opponent.ship.ship_type=ST_SHIP_GNAT;
    contact->opponent.ship.ship_size=st_shiptypes[ST_SHIP_GNAT].size;
    contact->opponent.ship.hull=contact->opponent.ship.max_hull=100u;
    contact->opponent.ship.pilot=contact->opponent.ship.fighter=contact->opponent.ship.engineer=5u;
    memset(contact->opponent.ship.weapon,-1,sizeof(contact->opponent.ship.weapon));
    memset(contact->opponent.ship.shield,-1,sizeof(contact->opponent.ship.shield));
    st_save_store_slots(ram,&game);
    assert(st_save_load_slots(&restored,ram));
    assert(st_game_encounter_action(&restored,255u)==ST_ENC_OUTCOME_INVALID);
    assert(memcmp(&game.encounter,&restored.encounter,sizeof(game.encounter))==0);

    contact=&restored.encounter.session;
    assert(st_game_encounter_action(&restored,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_STILL_FIGHTING);
    assert(contact->player.pilot==8u && contact->player.fighter==8u && contact->player.engineer==8u);
    st_save_store_slots(ram,&restored);
    assert(st_save_load_slots(&game,ram));
    contact=&game.encounter.session;
    assert(st_game_encounter_action(&game,ST_ENC_ACTION_ATTACK)==ST_ENC_OUTCOME_STILL_FIGHTING);
    assert(contact->player.pilot==8u && contact->player.fighter==8u && contact->player.engineer==8u);
}

static void test_compactor_sale(void){
    uint32_t credits;
    uint8_t capacity;
    assert(st_game_new(&game,71822u,ST_ENC_NORMAL));
    capacity=st_game_fuel_tanks(&game);
    /* Specialty gear enters careers outside the normal shop. */
    game.gadget[0]=ST_GADGET_FUEL_COMPACTOR;
    game.fuel=st_game_fuel_tanks(&game);
    assert(game.fuel>capacity);
    assert(st_game_sell_equipment(&game,ST_EQUIP_GADGET,0u)==ST_TRADE_OK);
    assert(game.fuel==capacity && game.gadget[0]<0);
    st_save_store_slots(ram,&game);
    assert(st_save_load_slots(&restored,ram) && restored.fuel==capacity);

    credits=game.credits;
    game.fuel=18u;
    assert(st_game_refuel(&game,1u)==ST_TRADE_NONE);
    assert(game.fuel==18u && game.credits==credits);
    game.fuel=(uint8_t)(capacity-1u);
    assert(st_game_refuel(&game,255u)==ST_TRADE_OK);
    assert(game.fuel==capacity && game.credits==credits-st_game_fuel_cost(&game));
}

int main(void){
    test_duplicate_purchases();
    test_gadget_skills();
    test_older_encounter_snapshot();
    test_compactor_sale();
    puts("PASS: gadget purchase limits, combat skills, save recovery and compactor fuel bounds");
    return 0;
}
