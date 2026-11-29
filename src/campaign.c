/* Original expedition contracts for Starport Trader.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef __SDCC
#pragma bank 13
#endif

#include "campaign_rules.h"

void st_campaign_init(STGame *game) ST_GAME_BANKED {
    STCampaign *campaign = &game->campaign;
    uint16_t distances[ST_CAMPAIGN_CONTRACTS];
    uint8_t i, world;

    campaign->home = game->current;
    for (i = 0u; i < ST_CAMPAIGN_CONTRACTS; ++i) {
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
        for (i = 0u; i < ST_CAMPAIGN_CONTRACTS; ++i) {
            uint8_t j;
            if (distance >= distances[i]) continue;
            for (j = ST_CAMPAIGN_CONTRACTS - 1u; j > i; --j) {
                distances[j] = distances[j - 1u];
                campaign->sites[j] = campaign->sites[j - 1u];
            }
            distances[i] = distance;
            campaign->sites[i] = world;
            break;
        }
    }
}

uint8_t st_campaign_valid(const STGame *game) ST_GAME_BANKED {
    const STCampaign *campaign = &game->campaign;
    uint8_t i, j;
    if (campaign->home >= ST_SYSTEMS) return 0u;
    for (i = 0u; i < ST_CAMPAIGN_CONTRACTS; ++i) {
        if (campaign->sites[i] >= ST_SYSTEMS || campaign->sites[i] == campaign->home ||
            campaign->phases[i] > ST_CAMPAIGN_DONE) return 0u;
        for (j = 0u; j < i; ++j)
            if (campaign->sites[i] == campaign->sites[j]) return 0u;
    }
    return 1u;
}

uint8_t st_campaign_world(const STGame *game, uint8_t contract) ST_GAME_BANKED {
    const STCampaign *campaign = &game->campaign;
    if (contract >= ST_CAMPAIGN_CONTRACTS) return ST_SYSTEMS;
    switch (campaign->phases[contract]) {
    case ST_CAMPAIGN_ACTIVE:
        return campaign->sites[contract];
    case ST_CAMPAIGN_OFFER:
    case ST_CAMPAIGN_REPORT:
        return campaign->home;
    default:
        return ST_SYSTEMS;
    }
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
        return ST_TRADE_OK;
    case ST_CAMPAIGN_ACTIVE:
        if (contract != ST_CAMPAIGN_SURVEY) return ST_TRADE_UNAVAILABLE;
        *phase = ST_CAMPAIGN_REPORT;
        return ST_TRADE_OK;
    case ST_CAMPAIGN_REPORT:
        result = fit_reward(game, contract);
        if (result == ST_TRADE_OK) *phase = ST_CAMPAIGN_DONE;
        return result;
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
