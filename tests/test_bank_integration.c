/* Original Palm loan/debt + game travel and SRAM integration.
 * Copyright (C) 2000-2005 Pieter Spronck; GPL-2.0-or-later.
 */
#include "game.h"
#include "save_codec.h"
#include <assert.h>
#include <stdio.h>
static STGame g,restored;
static volatile uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static uint8_t near_world(void){
    uint8_t i;
    for(i=0;i<ST_SYSTEMS;i++)
        if(i!=g.current &&
           st_travel_distance(&g.galaxy.systems[g.current],&g.galaxy.systems[i])<=g.fuel)
            return i;
    return g.current;
}
int main(void){
    uint32_t prev_cash;
    uint8_t dest;
    /* A loan quote must fit in the same wallet as its disbursement. */
    assert(st_game_new(&g,313177u,2u));
    g.credits=ST_MAX_CREDITS-1u;
    assert(st_game_available_loan(&g)==1u);
    assert(st_game_borrow(&g,500u)==1u && g.debt==1u);
    assert(g.credits==ST_MAX_CREDITS && st_game_available_loan(&g)==0u);
    assert(st_game_borrow(&g,500u)==0u && g.debt==1u);
    assert(st_game_repay(&g,1u)==1u && st_game_available_loan(&g)==1u);
    assert(st_game_new(&g,313177u,2u));
    assert(g.debt==0u);
    assert(st_game_available_loan(&g)>=1000u);
    prev_cash=g.credits;
    assert(st_game_borrow(&g,500u)==500u);
    assert(g.credits==prev_cash+500u && g.debt==500u);
    assert(st_game_repay(&g,200u)==200u);
    assert(g.credits==prev_cash+300u && g.debt==300u);
    dest=near_world();assert(dest!=g.current);
    prev_cash=g.credits;
    assert(st_game_travel(&g,dest)==ST_TRADE_OK);
    assert(g.credits==prev_cash-30u && g.debt==300u);
    st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&restored,ram));
    assert(restored.debt==300u && restored.credits==g.credits);
    assert(st_game_new(&g,222211u,2u));
    g.debt=100001u;
    dest=near_world();assert(dest!=g.current);
    prev_cash=g.credits;
    {uint8_t fuel=g.fuel,old_world=g.current;
      assert(st_game_travel(&g,dest)==ST_TRAVEL_DEBT_LIMIT);
      assert(g.credits==prev_cash && g.fuel==fuel &&
             g.current==old_world && g.debt==100001u);
    }
    assert(st_game_new(&g,222212u,2u));
    g.debt=50u;g.credits=0u;
    dest=near_world();assert(dest!=g.current);
    assert(st_game_travel(&g,dest)==ST_TRADE_OK);
    assert(g.debt==55u && g.credits==0u);
    assert(st_game_new(&g,222213u,2u));
    g.debt=100u;g.credits=1000u;g.fuel=0u;
    g.current=g.galaxy.wormholes[0];dest=g.galaxy.wormholes[1];
    assert(st_game_travel(&g,dest)==ST_TRADE_OK);
    assert(g.debt==100u && g.credits==940u);
    /* Gnat wormhole: 25*2=50 credits, plus 10% of 100 debt. */
    puts("PASS: loan limit, borrow/repay, 10% warp interest, no-funds interest, debt block, SRAM");
    return 0;
}
