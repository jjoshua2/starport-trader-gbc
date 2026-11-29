/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "campaign_rules.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static STGame game;

static void test_placement(void) {
    uint32_t seed;
    for (seed = 1UL; seed <= 32UL; ++seed) {
        STCampaign original;
        uint32_t rng;
        uint8_t world;
        uint16_t nearest;

        assert(st_game_new(&game, seed, (uint8_t)(seed % ST_DIFFICULTIES)));
        assert(st_campaign_valid(&game));
        assert(game.campaign.home == game.current);
        assert(game.campaign.phases[ST_CAMPAIGN_SURVEY] == ST_CAMPAIGN_OFFER);
        world = game.campaign.sites[ST_CAMPAIGN_SURVEY];
        assert(st_within_travel_range(&game.galaxy.systems[game.current],
                                      &game.galaxy.systems[world], game.fuel));
        nearest = st_squared_distance(&game.galaxy.systems[game.current],
                                      &game.galaxy.systems[world]);
        for (world = 0u; world < ST_SYSTEMS; ++world) {
            if (world == game.current) continue;
            assert(nearest <= st_squared_distance(&game.galaxy.systems[game.current],
                                                  &game.galaxy.systems[world]));
        }
        original = game.campaign;
        rng = game.galaxy.rng_state;
        st_campaign_init(&game);
        assert(!memcmp(&original, &game.campaign, sizeof(original)));
        assert(rng == game.galaxy.rng_state);
        game.campaign.sites[ST_CAMPAIGN_SURVEY] = game.campaign.sites[ST_CAMPAIGN_COURIER];
        assert(!st_campaign_valid(&game));
    }
}

static void test_survey(void) {
    uint8_t home, site;
    assert(st_game_new(&game, 841UL, 2u));
    home = game.campaign.home;
    site = game.campaign.sites[ST_CAMPAIGN_SURVEY];
    assert(st_campaign_world(&game, ST_CAMPAIGN_SURVEY) == home);
    assert(st_campaign_advance(&game, ST_CAMPAIGN_SURVEY) == ST_TRADE_OK);
    assert(st_campaign_world(&game, ST_CAMPAIGN_SURVEY) == site);
    assert(st_campaign_advance(&game, ST_CAMPAIGN_SURVEY) == ST_TRADE_UNAVAILABLE);
    assert(st_game_travel(&game, site) == ST_TRADE_OK);
    /* Orbital combat is exercised independently. Resume the docked state. */
    memset(&game.encounter, 0, sizeof(game.encounter));
    assert(st_campaign_advance(&game, ST_CAMPAIGN_SURVEY) == ST_TRADE_OK);
    assert(st_campaign_world(&game, ST_CAMPAIGN_SURVEY) == home);
    assert(st_game_refuel(&game, st_game_fuel_tanks(&game)) == ST_TRADE_OK);
    assert(st_game_travel(&game, home) == ST_TRADE_OK);
    memset(&game.encounter, 0, sizeof(game.encounter));

    game.gadget[0] = ST_GADGET_NAVIGATING;
    assert(st_campaign_advance(&game, ST_CAMPAIGN_SURVEY) == ST_TRADE_NO_SLOT);
    assert(game.gadget[0] == ST_GADGET_NAVIGATING);
    assert(game.campaign.phases[ST_CAMPAIGN_SURVEY] == ST_CAMPAIGN_REPORT);
    assert(st_game_sell_equipment(&game, ST_EQUIP_GADGET, 0u) == ST_TRADE_OK);
    assert(st_campaign_advance(&game, ST_CAMPAIGN_SURVEY) == ST_TRADE_OK);
    assert(game.gadget[0] == ST_GADGET_FUEL_COMPACTOR);
    assert(st_game_fuel_tanks(&game) == 18u);
    assert(st_campaign_world(&game, ST_CAMPAIGN_SURVEY) == ST_SYSTEMS);
    assert(st_campaign_advance(&game, ST_CAMPAIGN_SURVEY) == ST_TRADE_NONE);
}

static void test_orbital_contracts(void) {
    uint8_t home, contract;
    static const uint8_t kinds[] = { ST_ENC_DISTRESS, ST_ENC_CORSAIR };
    assert(st_game_new(&game, 5523UL, 2u));
    home = game.campaign.home;
    /* Commission a ship with a free weapons rack and shield slot for rewards. */
    game.credits = 100000UL;
    game.galaxy.systems[home].market.tech = 7u;
    assert(st_game_purchase_ship(&game, 4u) == ST_TRADE_OK);
    for (contract = ST_CAMPAIGN_COURIER; contract <= ST_CAMPAIGN_CORSAIR; ++contract) {
        uint8_t kind = kinds[contract - ST_CAMPAIGN_COURIER];
        assert(st_campaign_orbital_contact(&game) == ST_ENC_NONE);
        assert(st_campaign_advance(&game, contract) == ST_TRADE_OK);
        st_campaign_resolve_contact(&game, kind);
        assert(game.campaign.phases[contract] == ST_CAMPAIGN_ACTIVE);

        game.current = st_campaign_world(&game, contract);
        assert(st_campaign_orbital_contact(&game) == kind);
        assert(st_campaign_advance(&game, contract) == ST_TRADE_UNAVAILABLE);
        st_campaign_resolve_contact(&game, kind);
        assert(game.campaign.phases[contract] == ST_CAMPAIGN_ACTIVE);
        game.encounter.active = 1u;
        game.encounter.kind = ST_ENC_PIRATE;
        assert(st_campaign_orbital_contact(&game) == ST_ENC_NONE);
        st_campaign_resolve_contact(&game, kind);
        assert(game.campaign.phases[contract] == ST_CAMPAIGN_ACTIVE);
        game.encounter.kind = kind;
        st_campaign_resolve_contact(&game, kind);
        assert(game.campaign.phases[contract] == ST_CAMPAIGN_REPORT);
        game.encounter.active = 0u;
        assert(st_campaign_orbital_contact(&game) == ST_ENC_NONE);

        game.current = home;
        assert(st_campaign_advance(&game, contract) == ST_TRADE_OK);
        assert(st_campaign_advance(&game, contract) == ST_TRADE_NONE);
    }
    assert(game.shield[0] == ST_BUYABLE_SHIELDS);
    assert(game.shield_strength[0] == st_shields[ST_BUYABLE_SHIELDS].power);
    assert(game.weapon[0] == ST_BUYABLE_WEAPONS);
}

int main(void) {
    test_placement();
    test_survey();
    test_orbital_contracts();
    puts("expedition placement, objectives and equipment rewards passed");
    return 0;
}
