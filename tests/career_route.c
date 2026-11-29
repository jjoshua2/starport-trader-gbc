#include "career_route.h"
#include "map_projection.h"

uint8_t st_test_trade_route(STGame *game, const STTestTradeRoute *route) {
    unsigned turn;
    uint8_t good = route->good;
    if (good < ST_GOODS && st_game_buy(game, good, UINT16_MAX) != ST_TRADE_OK)
        return 0;
    if (st_game_travel(game, route->destination) != ST_TRADE_OK)
        return 0;
    for (turn = 0; game->encounter.active && turn < 200; turn++) {
        const STEncounterState *contact = &game->encounter;
        uint8_t action = ST_ENC_ACTION_IGNORE;
        if (contact->session.hostile || contact->kind == ST_ENC_PIRATE)
            action = ST_ENC_ACTION_FLEE;
        else if (contact->kind == ST_ENC_POLICE && !contact->session.police_pass &&
                 !contact->session.opponent_fleeing)
            action = ST_ENC_ACTION_INSPECT;
        if (st_game_encounter_action(game, action) == ST_ENC_OUTCOME_INVALID)
            return 0;
    }
    if (game->game_over || game->encounter.active)
        return 0;
    if (good < ST_GOODS && st_game_sell(game, good, UINT16_MAX) != ST_TRADE_OK)
        return 0;
    st_game_refuel(game, UINT8_MAX);
    st_game_repair(game, UINT16_MAX);
    return 1;
}

static uint8_t plan_greedy(const STGame *game, STTestTradeRoute *route) {
    STGame trial;
    STTestTradeRoute candidate;
    route->destination = ST_SYSTEMS;
    for (candidate.destination = 0; candidate.destination < ST_SYSTEMS; candidate.destination++) {
        if (!st_map_is_reachable(game, candidate.destination))
            continue;
        /* Leave contraband out of the controller replay. ST_GOODS denotes an empty run. */
        for (candidate.good = 0; candidate.good <= ST_GOODS; candidate.good++) {
            if (candidate.good == ST_GOOD_CRYSTALS || candidate.good == ST_GOOD_BLASTERS)
                continue;
            trial = *game;
            if (st_test_trade_route(&trial, &candidate) &&
                (route->destination == ST_SYSTEMS || trial.credits > route->credits)) {
                candidate.credits = trial.credits;
                *route = candidate;
            }
        }
    }
    return route->destination < ST_SYSTEMS;
}

/* A one-leg greedy player can get stuck shuttling around a poor market.
 * When its best immediate gain is small, search two-leg routes using only
 * real, affordable gameplay operations on copies. Keep the actual replay
 * on the same controller-only path and return the first leg's cash. */
uint8_t st_test_plan_trade(const STGame *game, STTestTradeRoute *route) {
    STTestTradeRoute first, second;
    STGame trial;
    uint32_t best_total=0;
    if(!plan_greedy(game,route))return 0;
    if(route->credits>=ST_TEST_RETIREMENT_TARGET ||
       (route->credits>game->credits && route->credits-game->credits>=1000u))
        return 1;
    for(first.destination=0;first.destination<ST_SYSTEMS;first.destination++){
        if(!st_map_is_reachable(game,first.destination))continue;
        for(first.good=0;first.good<=ST_GOODS;first.good++){
            uint32_t total;
            if(first.good==ST_GOOD_CRYSTALS || first.good==ST_GOOD_BLASTERS)continue;
            trial=*game;
            if(!st_test_trade_route(&trial,&first))continue;
            first.credits=trial.credits;
            total=first.credits;
            if(plan_greedy(&trial,&second) && second.credits>total)total=second.credits;
            if(total>best_total || (total==best_total && first.credits>route->credits)){
                best_total=total;
                *route=first;
            }
        }
    }
    return 1;
}
