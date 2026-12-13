/* Shared current-format showroom fixtures for ordinary and integrated ROMs.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_SHOWROOM_FIXTURE_H
#define ST_TEST_SHOWROOM_FIXTURE_H
#include "game.h"

static uint8_t st_test_showroom_fixture(STGame *g,uint8_t equipment){
    g->credits=equipment?500000UL:100000UL;
    g->galaxy.systems[g->current].market.tech=7u;
    if(!equipment){st_game_quotes(g);return 1u;}
    if(st_game_purchase_ship(g,7u)!=ST_TRADE_OK)return 0u;
    g->weapon[0]=3;g->weapon[1]=2;
    g->shield[0]=2;g->shield[1]=1;
    g->shield_strength[0]=275u;g->shield_strength[1]=100u;
    g->gadget[0]=0;g->gadget[1]=1;g->gadget[2]=5;
    return 1u;
}
#endif
