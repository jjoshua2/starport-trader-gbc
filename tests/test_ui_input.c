/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <assert.h>
#include <stdio.h>
#include "ui_input.h"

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
int main(void){
    cadence();safety();quantities();amounts();
    puts("PASS: input cadence, edge safety, and all quantity limits");
    return 0;
}
