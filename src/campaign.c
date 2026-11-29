/* Original expedition contracts for Starport Trader.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef __SDCC
#pragma bank 13
#endif

#include "campaign_rules.h"

static const uint8_t stop_counts[ST_CAMPAIGN_CHAINS] = {2u, 3u, 2u};
static const uint8_t route_offsets[ST_CAMPAIGN_CHAINS] = {0u, 1u, 3u};
static const uint16_t cash_rewards[ST_CAMPAIGN_CHAINS] = {550u, 400u, 650u};

static uint8_t pick_site(const STGame *game, uint8_t from,
                         const uint8_t *used, uint8_t used_count) {
    const STGalaxy *galaxy = &game->galaxy;
    uint8_t world, next = ST_SYSTEMS, fallback = ST_SYSTEMS;
    const uint16_t starter_limit = (ST_GNAT_FUEL_TANK + 1u) * (ST_GNAT_FUEL_TANK + 1u);
    uint16_t best = starter_limit, nearest = UINT16_MAX;

    if (from >= ST_SYSTEMS) return ST_SYSTEMS;
    for (world = 0u; world < ST_SYSTEMS; ++world) {
        uint16_t distance;
        uint8_t i;
        if (world == from) continue;
        distance = st_squared_distance(&galaxy->systems[from], &galaxy->systems[world]);
        if (distance < nearest) {
            nearest = distance;
            fallback = world;
        }
        if (distance >= best) continue;
        for (i = 0u; i < used_count && used[i] != world; ++i) {}
        if (i == used_count) {
            next = world;
            best = distance;
        }
    }
    if (next < ST_SYSTEMS) return next;
    /* Prefer a reachable checkpoint even if another route uses that port. */
    if (nearest < starter_limit) return fallback;
    /* A sparse wormhole stop may only be connected by the directional ring. */
    for (world = 0u; world < ST_WORMHOLES; ++world) {
        if (galaxy->wormholes[world] == from)
            return galaxy->wormholes[(world + 1u) % ST_WORMHOLES];
    }
    /* Upgraded ships can reach legacy anchor ports outside starter range.
     * The shortest crossing remains available in both directions. */
    return fallback;
}

void st_campaign_init_expansion(STGame *game) ST_GAME_BANKED {
    STCampaign *campaign = &game->campaign;
    uint8_t used[ST_CAMPAIGN_CONTRACTS + ST_CAMPAIGN_ROUTE_SITES + 1u];
    uint8_t i, n = 0u;

    used[n++] = campaign->home;
    for (i = 0u; i < ST_CAMPAIGN_BASE_CONTRACTS; ++i) used[n++] = campaign->sites[i];
    campaign->dispatch_days = 0u;
    for (i = 0u; i < ST_CAMPAIGN_CHAINS; ++i) {
        uint8_t contract = i + ST_CAMPAIGN_BASE_CONTRACTS;
        uint8_t step, from = pick_site(game, campaign->home, used, n);

        campaign->phases[contract] = ST_CAMPAIGN_OFFER;
        campaign->steps[i] = 0u;
        campaign->sites[contract] = from;
        used[n++] = from;
        for (step = 1u; step < stop_counts[i]; ++step) {
            from = pick_site(game, from, used, n);
            campaign->route_sites[route_offsets[i] + step - 1u] = from;
            used[n++] = from;
        }
    }
}

void st_campaign_init(STGame *game) ST_GAME_BANKED {
    STCampaign *campaign = &game->campaign;
    uint16_t distances[ST_CAMPAIGN_BASE_CONTRACTS];
    uint8_t i, world;

    campaign->home = game->current;
    for (i = 0u; i < ST_CAMPAIGN_BASE_CONTRACTS; ++i) {
        campaign->sites[i] = ST_SYSTEMS;
        campaign->phases[i] = ST_CAMPAIGN_OFFER;
        distances[i] = UINT16_MAX;
    }
    if (game->current >= ST_SYSTEMS) return;

    /* Keep the nearest separate sites, preferring the lower system ID on a tie.
     * Planet locations are fixed after generation, even as markets change. */
    for (world = 0u; world < ST_SYSTEMS; ++world) {
        uint16_t distance;
        if (world == game->current) continue;
        distance = st_squared_distance(&game->galaxy.systems[game->current],
                                       &game->galaxy.systems[world]);
        for (i = 0u; i < ST_CAMPAIGN_BASE_CONTRACTS; ++i) {
            uint8_t j;
            if (distance >= distances[i]) continue;
            for (j = ST_CAMPAIGN_BASE_CONTRACTS - 1u; j > i; --j) {
                distances[j] = distances[j - 1u];
                campaign->sites[j] = campaign->sites[j - 1u];
            }
            distances[i] = distance;
            campaign->sites[i] = world;
            break;
        }
    }
    st_campaign_init_expansion(game);
}

static uint8_t chain_site(const STCampaign *campaign, uint8_t chain, uint8_t step) {
    if (!step) return campaign->sites[chain + ST_CAMPAIGN_BASE_CONTRACTS];
    return campaign->route_sites[route_offsets[chain] + step - 1u];
}

uint8_t st_campaign_valid(const STGame *game) ST_GAME_BANKED {
    const STCampaign *campaign = &game->campaign;
    uint8_t i, j;
    if (campaign->home >= ST_SYSTEMS) return 0u;
    for (i = 0u; i < ST_CAMPAIGN_BASE_CONTRACTS; ++i) {
        if (campaign->sites[i] >= ST_SYSTEMS || campaign->sites[i] == campaign->home ||
            campaign->phases[i] > ST_CAMPAIGN_DONE) return 0u;
        for (j = 0u; j < i; ++j)
            if (campaign->sites[i] == campaign->sites[j]) return 0u;
    }
    for (i = 0u; i < ST_CAMPAIGN_CHAINS; ++i) {
        uint8_t contract = i + ST_CAMPAIGN_BASE_CONTRACTS;
        uint8_t phase = campaign->phases[contract];
        uint8_t steps = campaign->steps[i];
        uint8_t from = campaign->home;

        if (phase == ST_CAMPAIGN_ACTIVE) {
            if (steps >= stop_counts[i]) return 0u;
        } else if (phase == ST_CAMPAIGN_REPORT || phase == ST_CAMPAIGN_DONE) {
            if (steps != stop_counts[i]) return 0u;
        } else if (phase == ST_CAMPAIGN_OFFER ||
                   (contract == ST_CAMPAIGN_LANTERN && phase == ST_CAMPAIGN_EXPIRED)) {
            if (steps) return 0u;
        } else return 0u;

        for (j = 0u; j < stop_counts[i]; ++j) {
            uint8_t site = chain_site(campaign, i, j);
            if (site >= ST_SYSTEMS || site == from) return 0u;
            from = site;
        }
    }
    if (campaign->dispatch_days > ST_CAMPAIGN_DISPATCH_LIMIT) return 0u;
    if (campaign->dispatch_days &&
        (campaign->phases[ST_CAMPAIGN_LANTERN] != ST_CAMPAIGN_ACTIVE ||
         campaign->steps[ST_CAMPAIGN_LANTERN - ST_CAMPAIGN_BASE_CONTRACTS])) return 0u;
    return 1u;
}

uint8_t st_campaign_world(const STGame *game, uint8_t contract) ST_GAME_BANKED {
    const STCampaign *campaign = &game->campaign;
    if (contract >= ST_CAMPAIGN_CONTRACTS) return ST_SYSTEMS;
    switch (campaign->phases[contract]) {
    case ST_CAMPAIGN_ACTIVE:
        if (contract >= ST_CAMPAIGN_BASE_CONTRACTS) {
            uint8_t chain = contract - ST_CAMPAIGN_BASE_CONTRACTS;
            return campaign->steps[chain] < stop_counts[chain]
                ? chain_site(campaign, chain, campaign->steps[chain]) : ST_SYSTEMS;
        }
        return campaign->sites[contract];
    case ST_CAMPAIGN_OFFER:
    case ST_CAMPAIGN_REPORT:
    case ST_CAMPAIGN_EXPIRED:
        return campaign->home;
    default:
        return ST_SYSTEMS;
    }
}

uint16_t st_campaign_cash_reward(uint8_t contract) ST_GAME_BANKED {
    if (contract < ST_CAMPAIGN_BASE_CONTRACTS || contract >= ST_CAMPAIGN_CONTRACTS) return 0u;
    return cash_rewards[contract - ST_CAMPAIGN_BASE_CONTRACTS];
}

static uint8_t fit_reward(STGame *game, uint8_t contract) {
    const STShipType *ship = &st_shiptypes[game->ship_type];
    uint8_t capacity, i, free_slot = ST_SLOTS;
    int8_t gear;
    int8_t *slots;

    switch (contract) {
    case ST_CAMPAIGN_SURVEY:
        capacity = ship->gadget_slots;
        slots = game->gadget;
        gear = ST_GADGET_FUEL_COMPACTOR;
        break;
    case ST_CAMPAIGN_COURIER:
        capacity = ship->shield_slots;
        slots = game->shield;
        gear = ST_BUYABLE_SHIELDS;
        break;
    default:
        capacity = ship->weapon_slots;
        slots = game->weapon;
        gear = ST_BUYABLE_WEAPONS;
        break;
    }
    for (i = 0u; i < capacity; ++i) {
        if (slots[i] == gear) return ST_TRADE_OK;
        if (slots[i] < 0 && free_slot == ST_SLOTS) free_slot = i;
    }
    if (free_slot == ST_SLOTS) return ST_TRADE_NO_SLOT;
    slots[free_slot] = gear;
    if (contract == ST_CAMPAIGN_COURIER)
        game->shield_strength[free_slot] = st_shields[(uint8_t)gear].power;
    return ST_TRADE_OK;
}

static uint8_t advance_chain(STGame *game, uint8_t contract) {
    STCampaign *campaign = &game->campaign;
    uint8_t chain = contract - ST_CAMPAIGN_BASE_CONTRACTS;

    if (contract == ST_CAMPAIGN_GLASSWATER) {
        if (game->cargo[ST_GOOD_WATER] < ST_CAMPAIGN_WATER_UNITS) return ST_CAMPAIGN_NEED_CARGO;
        st_game_recycle_cargo(game, ST_GOOD_WATER, ST_CAMPAIGN_WATER_UNITS);
    } else if (contract == ST_CAMPAIGN_LANTERN) {
        /* The shuttle meets the escort at the refuge. Once launched, the
         * crew are clear of the damaged outpost and the deadline ends. */
        campaign->dispatch_days = 0u;
    }
    if (++campaign->steps[chain] == stop_counts[chain])
        campaign->phases[contract] = ST_CAMPAIGN_REPORT;
    return ST_TRADE_OK;
}

void st_campaign_tick(STGame *game) ST_GAME_BANKED {
    STCampaign *campaign = &game->campaign;
    if (campaign->phases[ST_CAMPAIGN_LANTERN] != ST_CAMPAIGN_ACTIVE ||
        campaign->steps[ST_CAMPAIGN_LANTERN - ST_CAMPAIGN_BASE_CONTRACTS]) return;
    if (campaign->dispatch_days) --campaign->dispatch_days;
    else campaign->phases[ST_CAMPAIGN_LANTERN] = ST_CAMPAIGN_EXPIRED;
}

uint8_t st_campaign_advance(STGame *game, uint8_t contract) ST_GAME_BANKED {
    uint8_t *phase, result;

    if (contract >= ST_CAMPAIGN_CONTRACTS || game->game_over || game->encounter.active)
        return ST_TRADE_UNAVAILABLE;
    phase = &game->campaign.phases[contract];
    if (*phase == ST_CAMPAIGN_DONE) return ST_TRADE_NONE;
    if (game->current != st_campaign_world(game, contract)) return ST_TRADE_UNAVAILABLE;

    switch (*phase) {
    case ST_CAMPAIGN_OFFER:
        *phase = ST_CAMPAIGN_ACTIVE;
        if (contract == ST_CAMPAIGN_LANTERN)
            game->campaign.dispatch_days = ST_CAMPAIGN_DISPATCH_LIMIT;
        return ST_TRADE_OK;
    case ST_CAMPAIGN_ACTIVE:
        if (contract >= ST_CAMPAIGN_BASE_CONTRACTS) return advance_chain(game, contract);
        if (contract != ST_CAMPAIGN_SURVEY) return ST_TRADE_UNAVAILABLE;
        *phase = ST_CAMPAIGN_REPORT;
        return ST_TRADE_OK;
    case ST_CAMPAIGN_REPORT:
        if (contract >= ST_CAMPAIGN_BASE_CONTRACTS) {
            uint16_t reward = st_campaign_cash_reward(contract);
            game->credits = reward > ST_MAX_CREDITS - game->credits
                ? ST_MAX_CREDITS : game->credits + reward;
            result = ST_TRADE_OK;
        } else result = fit_reward(game, contract);
        if (result == ST_TRADE_OK) *phase = ST_CAMPAIGN_DONE;
        return result;
    case ST_CAMPAIGN_EXPIRED:
        if (contract != ST_CAMPAIGN_LANTERN) return ST_TRADE_UNAVAILABLE;
        *phase = ST_CAMPAIGN_OFFER;
        return ST_TRADE_OK;
    default:
        return ST_TRADE_UNAVAILABLE;
    }
}

static uint8_t at_active_site(const STGame *game, uint8_t contract) {
    return game->campaign.phases[contract] == ST_CAMPAIGN_ACTIVE &&
           game->campaign.sites[contract] == game->current;
}

uint8_t st_campaign_orbital_contact(const STGame *game) ST_GAME_BANKED {
    if (game->game_over || game->encounter.active) return ST_ENC_NONE;
    if (at_active_site(game, ST_CAMPAIGN_COURIER)) return ST_ENC_DISTRESS;
    if (at_active_site(game, ST_CAMPAIGN_CORSAIR)) return ST_ENC_CORSAIR;
    return ST_ENC_NONE;
}

void st_campaign_resolve_contact(STGame *game, uint8_t kind) ST_GAME_BANKED {
    uint8_t contract;
    if (game->game_over || !game->encounter.active || game->encounter.kind != kind) return;
    if (kind == ST_ENC_DISTRESS) contract = ST_CAMPAIGN_COURIER;
    else if (kind == ST_ENC_CORSAIR) contract = ST_CAMPAIGN_CORSAIR;
    else return;
    if (at_active_site(game, contract))
        game->campaign.phases[contract] = ST_CAMPAIGN_REPORT;
}
