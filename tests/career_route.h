#ifndef STARPORT_TEST_CAREER_ROUTE_H
#define STARPORT_TEST_CAREER_ROUTE_H

#include "game.h"

#define ST_TEST_RETIREMENT_TARGET 500000UL

typedef struct {
    uint8_t destination, good;
    uint32_t credits;
} STTestTradeRoute;

uint8_t st_test_trade_route(STGame *game, const STTestTradeRoute *route);
uint8_t st_test_plan_trade(const STGame *game, STTestTradeRoute *route);

#endif
