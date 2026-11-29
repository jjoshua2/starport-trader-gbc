/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "campaign_rules.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static STGame game;

static void warp_to(uint8_t destination) {
    if (game.fuel < st_game_fuel_tanks(&game))
        assert(st_game_refuel(&game, st_game_fuel_tanks(&game)) == ST_TRADE_OK);
    assert(st_game_travel(&game, destination) == ST_TRADE_OK);
    /* Orbital combat has its own tests. Resume the docked state here. */
    memset(&game.encounter, 0, sizeof(game.encounter));
}

static void test_placement(void) {
    uint32_t seed;
    for (seed = 1UL; seed <= 32UL; ++seed) {
        STCampaign original;
        uint32_t rng;
        uint8_t world;
        uint8_t contract, stop;
        static const uint8_t stops[] = {2u, 3u, 2u};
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

        game.current = original.sites[ST_CAMPAIGN_SURVEY];
        game.campaign.phases[ST_CAMPAIGN_SURVEY] = ST_CAMPAIGN_REPORT;
        st_campaign_init_expansion(&game);
        assert(game.campaign.home == original.home);
        assert(!memcmp(original.sites, game.campaign.sites, sizeof(original.sites)));
        assert(game.campaign.phases[ST_CAMPAIGN_SURVEY] == ST_CAMPAIGN_REPORT);
        assert(rng == game.galaxy.rng_state);

        for (contract = ST_CAMPAIGN_GLASSWATER; contract < ST_CAMPAIGN_CONTRACTS; ++contract) {
            uint8_t chain = contract - ST_CAMPAIGN_BASE_CONTRACTS;
            game.current = game.campaign.home;
            assert(st_campaign_advance(&game, contract) == ST_TRADE_OK);
            for (stop = 0u; stop < stops[chain]; ++stop) {
                uint8_t target = st_campaign_world(&game, contract);
                assert(target < ST_SYSTEMS && target != game.current);
                assert(st_within_travel_range(&game.galaxy.systems[game.current],
                                              &game.galaxy.systems[target], ST_GNAT_FUEL_TANK) ||
                       st_is_wormhole_route(&game.galaxy, game.current, target));
                game.current = target;
                game.cargo[ST_GOOD_WATER] = ST_CAMPAIGN_WATER_UNITS;
                assert(st_campaign_advance(&game, contract) == ST_TRADE_OK);
                assert(st_campaign_valid(&game));
            }
            assert(st_campaign_world(&game, contract) == game.campaign.home);
        }
        game.campaign.steps[ST_CAMPAIGN_ECHO - ST_CAMPAIGN_BASE_CONTRACTS] = 9u;
        assert(!st_campaign_valid(&game));
        game.campaign.steps[ST_CAMPAIGN_ECHO - ST_CAMPAIGN_BASE_CONTRACTS] = 3u;
        assert(st_campaign_valid(&game));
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

static void test_long_range_anchor(void) {
    uint8_t world;
    const uint8_t home = 6u, near = 7u;
    assert(st_game_new(&game, 841UL, 2u));
    /* A Firefly can arrive at this port in a legacy game even though no
     * direct Gnat route or wormhole exits it. */
    for (world = 0u; world < ST_SYSTEMS; ++world)
        game.galaxy.systems[world].x = (uint8_t)(32u + world % 100u);
    game.galaxy.systems[home].x = 1u;
    game.galaxy.systems[home].y = 1u;
    game.galaxy.systems[near].x = 18u;
    game.galaxy.systems[near].y = 1u;
    game.current = near;
    game.ship_type = 2u;
    game.fuel = st_game_fuel_tanks(&game);
    assert(st_reachable_count(&game.galaxy, home, ST_GNAT_FUEL_TANK) == 0u);
    warp_to(home);
    /* The v5–v7 migration routine starts contracts at the current port. */
    st_campaign_init(&game);
    assert(st_campaign_valid(&game));
    assert(st_campaign_advance(&game, ST_CAMPAIGN_LANTERN) == ST_TRADE_OK);
    assert(st_campaign_world(&game, ST_CAMPAIGN_LANTERN) == near);
    warp_to(near);
    warp_to(home);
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

static void test_glasswater(void) {
    uint8_t contract = ST_CAMPAIGN_GLASSWATER, first, second;
    uint16_t stock;
    uint32_t credits;

    assert(st_game_new(&game, 841UL, 2u));
    assert(st_campaign_advance(&game, contract) == ST_TRADE_OK);
    first = st_campaign_world(&game, contract);
    assert(st_campaign_advance(&game, contract) == ST_TRADE_UNAVAILABLE);
    warp_to(first);
    assert(st_campaign_advance(&game, contract) == ST_CAMPAIGN_NEED_CARGO);
    assert(st_campaign_world(&game, contract) == first);
    game.cargo[ST_GOOD_WATER] = 10u;
    game.cost_basis[ST_GOOD_WATER] = 101u;
    game.sell_price[ST_GOOD_WATER] = 0u;
    credits = game.credits;
    stock = game.galaxy.systems[first].stock[ST_GOOD_WATER];
    assert(st_campaign_advance(&game, contract) == ST_TRADE_OK);
    assert(game.cargo[ST_GOOD_WATER] == 6u && game.cost_basis[ST_GOOD_WATER] == 60u);
    assert(game.credits == credits && game.galaxy.systems[first].stock[ST_GOOD_WATER] == stock);
    second = st_campaign_world(&game, contract);
    assert(second != first && st_campaign_advance(&game, contract) == ST_TRADE_UNAVAILABLE);
    warp_to(second);
    assert(st_campaign_advance(&game, contract) == ST_TRADE_OK);
    assert(game.cargo[ST_GOOD_WATER] == 2u && game.cost_basis[ST_GOOD_WATER] == 20u);
    assert(st_campaign_world(&game, contract) == game.campaign.home);
    warp_to(first);
    warp_to(game.campaign.home);
    credits = game.credits;
    assert(st_campaign_advance(&game, contract) == ST_TRADE_OK);
    assert(game.credits == credits + st_campaign_cash_reward(contract));
    assert(st_campaign_advance(&game, contract) == ST_TRADE_NONE);
    assert(st_campaign_valid(&game));
}

static void test_lantern(void) {
    uint8_t contract = ST_CAMPAIGN_LANTERN, first, second, day;
    assert(st_game_new(&game, 5523UL, 2u));
    assert(st_campaign_advance(&game, contract) == ST_TRADE_OK);
    first = st_campaign_world(&game, contract);
    assert(game.campaign.dispatch_days == ST_CAMPAIGN_DISPATCH_LIMIT);

    for (day = 0u; day < ST_CAMPAIGN_DISPATCH_LIMIT; ++day) st_campaign_tick(&game);
    assert(game.campaign.dispatch_days == 0u);
    assert(game.campaign.phases[contract] == ST_CAMPAIGN_ACTIVE);
    st_campaign_tick(&game);
    assert(game.campaign.phases[contract] == ST_CAMPAIGN_EXPIRED);
    assert(st_campaign_world(&game, contract) == game.campaign.home);
    game.current = first;
    assert(st_campaign_advance(&game, contract) == ST_TRADE_UNAVAILABLE);
    game.current = game.campaign.home;
    assert(st_campaign_advance(&game, contract) == ST_TRADE_OK);
    assert(game.campaign.phases[contract] == ST_CAMPAIGN_OFFER);
    assert(st_campaign_advance(&game, contract) == ST_TRADE_OK);

    for (day = 0u; day < ST_CAMPAIGN_DISPATCH_LIMIT; ++day) st_campaign_tick(&game);
    game.current = first;
    assert(st_campaign_advance(&game, contract) == ST_TRADE_OK);
    assert(game.campaign.dispatch_days == 0u);
    for (day = 0u; day < 12u; ++day) st_campaign_tick(&game);
    assert(game.campaign.phases[contract] == ST_CAMPAIGN_ACTIVE);
    second = st_campaign_world(&game, contract);
    assert(second != first);
    warp_to(second);
    assert(st_campaign_advance(&game, contract) == ST_TRADE_OK);
    assert(game.campaign.phases[contract] == ST_CAMPAIGN_REPORT);
    game.current = game.campaign.home;
    game.credits = ST_MAX_CREDITS - 1u;
    assert(st_campaign_advance(&game, contract) == ST_TRADE_OK);
    assert(game.credits == ST_MAX_CREDITS);
    assert(st_campaign_valid(&game));
}

int main(void) {
    test_placement();
    test_long_range_anchor();
    test_survey();
    test_orbital_contracts();
    test_glasswater();
    test_lantern();
    puts("PASS: expedition routes, equipment and cash rewards, cargo handoffs and retryable rescue deadline");
    return 0;
}
