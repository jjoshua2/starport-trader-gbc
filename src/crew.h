#ifndef STARPORT_CREW_H
#define STARPORT_CREW_H

#include "game.h"

#define ST_CREW_ROLES 4u

typedef struct {
    char name[17];
    uint8_t bonus,wage;
} STCrewOffer;

uint8_t st_crew_capacity(uint8_t ship_type) ST_GAME_BANKED;
uint8_t st_crew_count(const STGame *game) ST_GAME_BANKED;
uint8_t st_crew_has_role(const STGame *game,uint8_t role) ST_GAME_BANKED;
uint8_t st_crew_valid(const STGame *game) ST_GAME_BANKED;
uint8_t st_crew_role_wage(uint8_t role) ST_GAME_BANKED;
uint8_t st_crew_skill_bonus(const STGame *game,uint8_t role) ST_GAME_BANKED;
uint8_t st_crew_candidate_at_port(const STGame *game,uint8_t role) ST_GAME_BANKED;
void st_crew_describe(const STGame *game,uint8_t role,STCrewOffer *offer) ST_GAME_BANKED;
uint16_t st_crew_wages(const STGame *game) ST_GAME_BANKED;
uint8_t st_crew_hire(STGame *game,uint8_t role) ST_GAME_BANKED;
uint8_t st_crew_dismiss(STGame *game,uint8_t role) ST_GAME_BANKED;
void st_crew_refresh(STGame *game) ST_GAME_BANKED;
void st_game_refresh_buy_quotes(STGame *game) ST_GAME_BANKED;

#endif
