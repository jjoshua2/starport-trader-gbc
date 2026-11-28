/* Crew contracts for Starport Trader.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef __SDCC
#pragma bank 9
#endif
#include "crew.h"

static const uint8_t role_wages[ST_CREW_ROLES]={24u,28u,22u,20u};

uint8_t st_crew_capacity(uint8_t ship_type) ST_GAME_BANKED {
    uint8_t quarters;
    if(ship_type>=ST_SHIPS)return 0u;
    quarters=st_shiptypes[ship_type].crew_quarters;
    /* The captain occupies the first berth. */
    return quarters ? (uint8_t)(quarters-1u) : 0u;
}

uint8_t st_crew_has_role(const STGame *game,uint8_t role) ST_GAME_BANKED {
    return role<ST_CREW_ROLES && (game->services.crew_roles & (1u<<role))!=0u;
}

uint8_t st_crew_count(const STGame *game) ST_GAME_BANKED {
    uint8_t role,count=0u,roles=game->services.crew_roles;
    for(role=0u;role<ST_CREW_ROLES;role++){
        count+=(uint8_t)(roles&1u);
        roles>>=1u;
    }
    return count;
}

uint8_t st_crew_valid(const STGame *game) ST_GAME_BANKED {
    return !(game->services.crew_roles>>ST_CREW_ROLES) &&
           st_crew_count(game)<=st_crew_capacity(game->ship_type);
}

uint8_t st_crew_role_wage(uint8_t role) ST_GAME_BANKED {
    return role<ST_CREW_ROLES ? role_wages[role] : 0u;
}

uint16_t st_crew_wages(const STGame *game) ST_GAME_BANKED {
    uint8_t role;
    uint16_t wages=0u;
    for(role=0u;role<ST_CREW_ROLES;role++)
        if(st_crew_has_role(game,role))wages+=role_wages[role];
    return wages;
}

void st_crew_refresh(STGame *game) ST_GAME_BANKED {
    uint8_t skill=st_game_effective_skill(game,ST_SKILL_TRADER);
    if(skill==game->trader_skill)return;
    game->trader_skill=skill;
    st_game_refresh_buy_quotes(game);
}

uint8_t st_crew_hire(STGame *game,uint8_t role) ST_GAME_BANKED {
    uint8_t wage;
    if(game->game_over || game->encounter.active || role>=ST_CREW_ROLES)
        return ST_TRADE_UNAVAILABLE;
    if(st_crew_has_role(game,role))return ST_TRADE_NONE;
    if(st_crew_count(game)>=st_crew_capacity(game->ship_type))return ST_TRADE_NO_SLOT;
    wage=role_wages[role];
    if(game->credits<wage)return ST_TRADE_NO_FUNDS;

    /* A sign-on payment covers work at this port, even if later dismissed. */
    game->credits-=wage;
    if(wage>UINT32_MAX-game->services.fees_paid)game->services.fees_paid=UINT32_MAX;
    else game->services.fees_paid+=wage;
    game->services.crew_roles|=(uint8_t)(1u<<role);
    st_crew_refresh(game);
    return ST_TRADE_OK;
}

uint8_t st_crew_dismiss(STGame *game,uint8_t role) ST_GAME_BANKED {
    if(game->game_over || game->encounter.active || role>=ST_CREW_ROLES)
        return ST_TRADE_UNAVAILABLE;
    if(!st_crew_has_role(game,role))return ST_TRADE_NONE;

    game->services.crew_roles&=(uint8_t)~(1u<<role);
    st_crew_refresh(game);
    return ST_TRADE_OK;
}
