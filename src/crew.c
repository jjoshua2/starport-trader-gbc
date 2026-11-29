/* Shipyard specialists and compatibility with v7 preview contracts.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifdef __SDCC
#pragma bank 9
#endif
#include "crew.h"

static const uint8_t role_wages[ST_CREW_ROLES]={24u,28u,22u,20u};
static const STCrewOffer specialists[ST_CREW_ROLES]={
    {"Sable Osei",3u,32u},
    {"Niko Vale",4u,42u},
    {"Mara Quill",2u,25u},
    {"Tess Hadi",3u,30u}
};

static uint8_t is_specialist(const STGame *game,uint8_t role){
    return (game->services.crew_specialists & (1u<<role))!=0u;
}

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
           !(game->services.crew_specialists & (uint8_t)~game->services.crew_roles) &&
           st_crew_count(game)<=st_crew_capacity(game->ship_type);
}

uint8_t st_crew_role_wage(uint8_t role) ST_GAME_BANKED {
    return role<ST_CREW_ROLES ? role_wages[role] : 0u;
}

uint8_t st_crew_skill_bonus(const STGame *game,uint8_t role) ST_GAME_BANKED {
    if(!st_crew_has_role(game,role))return 0u;
    return is_specialist(game,role) ? specialists[role].bonus : 2u;
}

uint8_t st_crew_candidate_at_port(const STGame *game,uint8_t role) ST_GAME_BANKED {
    uint8_t tech;
    if(role>=ST_CREW_ROLES || game->current>=ST_SYSTEMS)return 0u;
    tech=game->galaxy.systems[game->current].market.tech;
    /* Major shipyards list all candidates. Other ports have a local contact. */
    return tech>=6u || (game->current+tech)%ST_CREW_ROLES==role;
}

void st_crew_describe(const STGame *game,uint8_t role,STCrewOffer *offer) ST_GAME_BANKED {
    if(role>=ST_CREW_ROLES){
        *offer=(STCrewOffer){"",0u,0u};
    }else if(st_crew_has_role(game,role) && !is_specialist(game,role)){
        *offer=(STCrewOffer){"Reserve contract",2u,role_wages[role]};
    }else{
        *offer=specialists[role];
    }
}

uint16_t st_crew_wages(const STGame *game) ST_GAME_BANKED {
    uint8_t role;
    uint16_t wages=0u;
    for(role=0u;role<ST_CREW_ROLES;role++)
        if(st_crew_has_role(game,role))
            wages+=is_specialist(game,role) ? specialists[role].wage : role_wages[role];
    return wages;
}

void st_crew_refresh(STGame *game) ST_GAME_BANKED {
    uint8_t skill=st_game_effective_skill(game,ST_SKILL_TRADER);
    if(skill==game->trader_skill)return;
    game->trader_skill=skill;
    st_game_refresh_buy_quotes(game);
}

uint8_t st_crew_hire(STGame *game,uint8_t role) ST_GAME_BANKED {
    uint8_t role_bit;
    if(game->game_over || game->encounter.active || !st_crew_candidate_at_port(game,role))
        return ST_TRADE_UNAVAILABLE;
    if(st_crew_has_role(game,role))return ST_TRADE_NONE;
    if(st_crew_count(game)>=st_crew_capacity(game->ship_type))return ST_TRADE_NO_SLOT;
    if(game->credits<st_game_next_service_cost(game)+specialists[role].wage)
        return ST_TRADE_NO_FUNDS;

    role_bit=(uint8_t)(1u<<role);
    game->services.crew_specialists|=role_bit;
    game->services.crew_roles|=role_bit;
    st_crew_refresh(game);
    return ST_TRADE_OK;
}

uint8_t st_crew_dismiss(STGame *game,uint8_t role) ST_GAME_BANKED {
    if(game->game_over || game->encounter.active || role>=ST_CREW_ROLES)
        return ST_TRADE_UNAVAILABLE;
    if(!st_crew_has_role(game,role))return ST_TRADE_NONE;

    game->services.crew_roles&=(uint8_t)~(1u<<role);
    game->services.crew_specialists&=(uint8_t)~(1u<<role);
    st_crew_refresh(game);
    return ST_TRADE_OK;
}
