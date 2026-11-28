#ifndef STARPORT_TEST_CHARTER_ROUTE_H
#define STARPORT_TEST_CHARTER_ROUTE_H

#include "game.h"

typedef struct {
    uint8_t destination, good;
    uint32_t credits;
} STTestTradeRoute;

uint8_t st_test_trade_route(STGame *game, const STTestTradeRoute *route);
uint8_t st_test_plan_trade(const STGame *game, STTestTradeRoute *route);

#endif
