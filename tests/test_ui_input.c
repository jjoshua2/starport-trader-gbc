/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <stdio.h>
#include "ui_input.h"
#include "market_profit_math.h"

enum { RIGHT=1, LEFT=2, UP=4, DOWN=8, A=16, B=32, SELECT=64, START=128 };
#define UD (UP|DOWN)
#define DIR (UD|LEFT|RIGHT)

static void cadence(void){
    STUIInput s={0};
    unsigned frame;
    for(frame=0;frame<=90;frame++){
        unsigned expected=frame==0 || (frame>=18 && frame<=60 && (frame-18)%6==0) || (frame>60 && (frame-60)%3==0);
        assert(st_ui_input(&s,DOWN,UD)==(expected?DOWN:0));
    }
    for(frame=0;frame<90;frame++)assert(!st_ui_input(&s,0,UD));
    assert(st_ui_input(&s,DOWN,UD)==DOWN);
    for(frame=1;frame<18;frame++)assert(!st_ui_input(&s,DOWN,UD));
    assert(st_ui_input(&s,UP,UD)==UP);
    for(frame=1;frame<18;frame++)assert(!st_ui_input(&s,UP,UD));
    assert(st_ui_input(&s,UP,UD)==UP);
}

static void safety(void){
    STUIInput s={0};
    unsigned frame;
    uint8_t actions[]={A,B,START,SELECT,LEFT,RIGHT};
    unsigned i;
    for(i=0;i<sizeof(actions);i++){
        assert(st_ui_input(&s,actions[i],UD)==actions[i]);
        for(frame=0;frame<100;frame++)assert(!st_ui_input(&s,actions[i],UD));
        assert(!st_ui_input(&s,0,UD));
    }
    assert(st_ui_input(&s,DOWN,UD)==DOWN);
    st_ui_disarm(&s); /* page transition while held */
    for(frame=0;frame<100;frame++)assert(!st_ui_input(&s,DOWN,DIR));
    assert(!st_ui_input(&s,0,DIR));
    assert(st_ui_input(&s,DOWN,DIR)==DOWN);
    assert(st_ui_input(&s,DOWN|A,DIR)==A);
    for(frame=0;frame<100;frame++)assert(!st_ui_input(&s,DOWN|A,DIR));
    for(frame=0;frame<100;frame++)assert(!st_ui_input(&s,DOWN,DIR));
    assert(!st_ui_input(&s,0,DIR));
    assert(st_ui_input(&s,UP|DOWN,DIR)==(UP|DOWN));
    for(frame=0;frame<100;frame++)assert(!st_ui_input(&s,UP|DOWN,DIR));
    for(frame=0;frame<100;frame++)assert(!st_ui_input(&s,UP,DIR));
    assert(!st_ui_input(&s,0,DIR));
    assert(st_ui_input(&s,RIGHT,DIR)==RIGHT);
    assert(!st_ui_input(&s,RIGHT,0)); /* arrival/disabled context */
    for(frame=0;frame<100;frame++)assert(!st_ui_input(&s,RIGHT,DIR));
    assert(!st_ui_input(&s,0,DIR));
    assert(st_ui_input(&s,A|B,DIR)==(A|B)); /* retain caller's cancel precedence */
}

static void port_start(void){
    uint8_t held=0u;
    unsigned i,n;
    for(n=1u;n<ST_PORT_EXIT_HOLD_FRAMES;n++){
        assert(st_ui_port_start(&held,START,START,1u,START)==ST_PORT_START_WAIT);
        for(i=1u;i<n;i++)
            assert(st_ui_port_start(&held,START,0u,1u,START)==ST_PORT_START_WAIT);
        assert(st_ui_port_start(&held,0u,0u,1u,START)==ST_PORT_START_TAP);
        assert(st_ui_port_start(&held,0u,0u,1u,START)==ST_PORT_START_PASS);
    }
    assert(st_ui_port_start(&held,START,START,1u,START)==ST_PORT_START_WAIT);
    for(i=1u;i<ST_PORT_EXIT_HOLD_FRAMES-1u;i++)
        assert(st_ui_port_start(&held,START,0u,1u,START)==ST_PORT_START_WAIT);
    assert(st_ui_port_start(&held,START,0u,1u,START)==ST_PORT_START_EXIT);
    /* A long hold and any chord on title cannot start another action. */
    for(i=0u;i<200u;i++)
        assert(st_ui_port_start(&held,START|A,A,0u,START)==ST_PORT_START_WAIT);
    assert(st_ui_port_start(&held,A,0u,0u,START)==ST_PORT_START_WAIT);
    assert(st_ui_port_start(&held,0u,0u,0u,START)==ST_PORT_START_WAIT);
    assert(st_ui_port_start(&held,START,START,0u,START)==ST_PORT_START_PASS);
    /* Pressing START outside a landed hub, or holding it into one, must
     * not arm a title exit. Other-key chords cancel without saving. */
    assert(st_ui_port_start(&held,START,0u,1u,START)==ST_PORT_START_PASS);
    assert(st_ui_port_start(&held,START|B,START|B,1u,START)==ST_PORT_START_WAIT);
    assert(st_ui_port_start(&held,START,0u,1u,START)==ST_PORT_START_WAIT);
    assert(st_ui_port_start(&held,0u,0u,1u,START)==ST_PORT_START_WAIT);
    assert(st_ui_port_start(&held,START,START,1u,START)==ST_PORT_START_WAIT);
    assert(st_ui_port_start(&held,START|RIGHT,RIGHT,1u,START)==ST_PORT_START_WAIT);
    assert(st_ui_port_start(&held,0u,0u,1u,START)==ST_PORT_START_WAIT);
    assert(st_ui_port_start(&held,B,B,1u,START)==ST_PORT_START_PASS);
    /* Eligibility can disappear mid-gesture: never dispatch a tap or exit. */
    assert(st_ui_port_start(&held,START,START,1u,START)==ST_PORT_START_WAIT);
    assert(st_ui_port_start(&held,START,0u,0u,START)==ST_PORT_START_WAIT);
    for(i=0;i<200u;i++)assert(st_ui_port_start(&held,START,0u,1u,START)==ST_PORT_START_WAIT);
    assert(st_ui_port_start(&held,0u,0u,1u,START)==ST_PORT_START_WAIT);
    assert(st_ui_port_start(&held,START,START,0u,START)==ST_PORT_START_PASS);
    assert(st_ui_port_start(&held,START,0u,1u,START)==ST_PORT_START_PASS);
}

static void quantities(void){
    unsigned q,limit;
    static const int8_t deltas[]={-5,-1,0,1,5};
    for(limit=0;limit<=75;limit++)for(q=0;q<=255;q++){
        unsigned i;
        unsigned toggled=st_ui_quantity_toggle_max((uint8_t)q,(uint8_t)limit);
        assert(toggled==(limit?(q==limit?1u:limit):0u));
        for(i=0;i<sizeof(deltas);i++){
            int expected=(int)(q>limit?limit:q)+deltas[i];
            if(expected<1)expected=1;
            if(expected>(int)limit)expected=(int)limit;
            assert(st_ui_quantity((uint8_t)q,(uint8_t)limit,deltas[i])==expected);
        }
    }
}
static void amounts(void){
    static const uint32_t limits[]={0UL,1UL,499UL,500UL,25000UL,99999999UL,UINT32_MAX};
    unsigned i;
    for(i=0u;i<sizeof(limits)/sizeof(limits[0]);i++){
        uint32_t n=limits[i];
        assert(st_ui_amount(0,n,500,0)==0);
        assert(st_ui_amount(n,n,500,1)==n);
        assert(st_ui_amount(0,n,UINT32_MAX,1)==n);
        assert(st_ui_amount(n,n,UINT32_MAX,0)==0);
        assert(st_ui_amount(UINT32_MAX,n,0,1)==n);
    }
    assert(st_ui_amount(123,1000,100,1)==223);
    assert(st_ui_amount(123,1000,10,0)==113);
}
static void market_profit(void){
    unsigned n,i;
    uint8_t held=0;
    STMarketMargin m;
    for(n=1;n<ST_MARKET_PROFIT_HOLD_FRAMES;n++){
        assert(st_ui_market_select(&held,SELECT,SELECT,1,SELECT)==ST_PORT_START_WAIT);
        for(i=1;i<n;i++)assert(st_ui_market_select(&held,SELECT,0,1,SELECT)==ST_PORT_START_WAIT);
        assert(st_ui_market_select(&held,0,0,1,SELECT)==ST_PORT_START_TAP);
    }
    assert(st_ui_market_select(&held,SELECT,SELECT,1,SELECT)==ST_PORT_START_WAIT);
    for(i=1;i<ST_MARKET_PROFIT_HOLD_FRAMES-1;i++)
        assert(st_ui_market_select(&held,SELECT,0,1,SELECT)==ST_PORT_START_WAIT);
    assert(st_ui_market_select(&held,SELECT,0,1,SELECT)==ST_PORT_START_EXIT);
    for(i=0;i<100;i++)assert(st_ui_market_select(&held,SELECT,0,1,SELECT)==ST_PORT_START_WAIT);
    assert(st_ui_market_select(&held,0,0,1,SELECT)==ST_PORT_START_WAIT);
    assert(st_ui_market_select(&held,SELECT,SELECT,1,SELECT)==ST_PORT_START_WAIT);
    assert(st_ui_market_select(&held,SELECT|A,A,1,SELECT)==ST_PORT_START_WAIT);
    assert(st_ui_market_select(&held,0,0,1,SELECT)==ST_PORT_START_WAIT);
    assert(st_ui_market_select(&held,SELECT,SELECT,0,SELECT)==ST_PORT_START_PASS);
    m=st_market_margin(0,10,0);assert(!m.known);
    m=st_market_margin(1,0,100);assert(!m.known);
    m=st_market_margin(5,100,500);assert(m.known&&!m.sign&&!m.total);
    m=st_market_margin(5,100,499);assert(m.sign==1&&!m.unit&&m.total==1&&!m.strong);
    m=st_market_margin(5,100,501);assert(m.sign==-1&&!m.unit&&m.total==1&&!m.strong);
    m=st_market_margin(5,120,500);assert(m.sign==1&&m.unit==20&&m.strong);
    m=st_market_margin(5,119,500);assert(m.sign==1&&m.unit==19&&!m.strong);
    m=st_market_margin(5,80,500);assert(m.sign==-1&&m.unit==20&&m.strong);
    m=st_market_margin(5,81,500);assert(m.sign==-1&&m.unit==19&&!m.strong);
    m=st_market_margin(75,65535,0);assert(m.sign==1&&m.unit==65535&&m.total==4915125UL&&m.strong);
    m=st_market_margin(75,1,4915125UL);assert(m.sign==-1&&m.unit==65534&&m.strong);
}
int main(void){
    cadence();safety();port_start();quantities();amounts();market_profit();
    puts("PASS: input cadence, edge safety, and all quantity limits");
    return 0;
}
