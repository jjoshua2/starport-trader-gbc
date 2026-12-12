/* Orbital transaction execution, split from the crowded encounter bank.
 * Original Space Trader 1.2.2 (C) Pieter Spronck, GPL-2.0-or-later. */
#ifdef __SDCC
#pragma bank 15
#endif
#include "lifetime.h"
#include "game.h"

uint8_t st_game_encounter_trade_amount(STGame *g,uint8_t action,uint8_t good,uint16_t amount) ST_ENC_GAME_BANKED {
    STOpponent *trader;
    uint16_t n=st_game_encounter_trade_limit(g,action,good),price,old;
    uint32_t total;
    if(!n || !amount)return ST_ENC_OUTCOME_INVALID;
    if(amount>n)amount=n;
    price=st_game_encounter_quote(g,action,good);total=(uint32_t)price*amount;
    trader=&g->encounter.session.opponent;
    if(action==ST_ENC_ACTION_BUY){
        trader->cargo[good]-=amount;g->cargo[good]+=amount;
        g->cost_basis[good]+=total;g->credits-=total;
    }else{
        uint32_t credits=g->credits,basis=g->cost_basis[good];
        trader->cargo[good]+=amount;old=g->cargo[good];g->cargo[good]-=amount;
        /* Clear Marie's customs flag before another contact can restock crystals. */
        if(!g->cargo[ST_GOOD_CRYSTALS])g->marie_pending=0u;
        g->cost_basis[good]=(g->cost_basis[good]*g->cargo[good])/old;
        g->credits+=total;
        if(g->credits>ST_MAX_CREDITS)g->credits=ST_MAX_CREDITS;
        st_lifetime_sale(g,g->credits-credits,basis-g->cost_basis[good]);
    }
    /* Palm TradeInOrbit has a single quantity dialog and resumes travel. */
    (void)st_game_encounter_next(g);
    return ST_ENC_OUTCOME_TRADED;
}
uint8_t st_game_encounter_trade(STGame *g,uint8_t action,uint8_t good) ST_ENC_GAME_BANKED {
    return st_game_encounter_trade_amount(g,action,good,1u);
}
