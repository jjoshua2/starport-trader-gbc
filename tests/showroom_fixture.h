/* Shared current-format showroom fixtures for ordinary and integrated ROMs.
 * SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef ST_TEST_SHOWROOM_FIXTURE_H
#define ST_TEST_SHOWROOM_FIXTURE_H
#include "game.h"
#include <stdio.h>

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

/* Og may legitimately award one shield per complete ten-good cargo set.
 * Start with purchased hulls, earn every shield through the production
 * reward, then use distinct legal damage levels to expose transfer order. */
static uint8_t st_test_ship_transfer_fixture(STGame *g,uint8_t count){
    uint8_t i,j;
    if(count!=2u && count!=3u)return 0u;
    g->credits=500000UL;
    g->current=70u; /* Og */
    g->galaxy.systems[g->current].market.tech=7u;
    st_game_mark_visited(g,g->current);
    st_game_quotes(g);
    if(st_game_purchase_ship(g,count==2u?4u:8u)!=ST_TRADE_OK)return 0u;
    for(i=0u;i<count;i++){
        for(j=0u;j<ST_GOODS;j++)g->cargo[j]=1u;
        if(!st_game_og_reward(g))return 0u;
        if(g->shield[i]!=ST_BUYABLE_SHIELDS || g->shield_strength[i]!=350u)return 0u;
    }
    for(i=0u;i<count;i++)g->shield_strength[i]=(uint16_t)(123u+111u*i);
    return 1u;
}

/* Read actual decoded saves, keeping native assertions independent of
 * the ordinary/integrated payload layout and private WRAM addresses. */
static void st_test_ship_transfer_state(const STGame *g){
    uint8_t i;
    printf("%u %lu",(unsigned)g->ship_type,(unsigned long)g->credits);
    for(i=0u;i<ST_SLOTS;i++)printf(" %d %u",(int)g->shield[i],(unsigned)g->shield_strength[i]);
    putchar('\n');
}
#endif
