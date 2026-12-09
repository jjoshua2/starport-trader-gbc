/* Tests the same row renderer/controller that the GBC renderer calls. */
#include "achievement_ui.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void set(uint8_t *mask,unsigned id){mask[id>>3]|=(uint8_t)(1u<<(id&7u));}
static void expect(const STAchUI *u,const STAchView *v,uint8_t row,const char *text){char buf[21];st_ach_ui_row(u,v,row,buf);assert(!strcmp(buf,text));}
static void detail(STAchUI *u,const STAchView *v,uint8_t cat,uint8_t cursor){st_ach_ui_open(u);u->category=cat;assert(st_ach_ui_key(u,v,ST_ACH_UI_A)==ST_ACH_UI_REDRAW);u->cursor=cursor;assert(st_ach_ui_key(u,v,ST_ACH_UI_A)==ST_ACH_UI_REDRAW);}
int main(void){
    STAchView v={0};STAchUI u;STAchToast t={0};unsigned i,j,cat,seen=0;char row[21];
    st_ach_ui_open(&u);expect(&u,&v,1u,"Earned: 0/64");expect(&u,&v,4u,">Getting Started 0/9");
    assert(st_ach_ui_key(&u,&v,ST_ACH_UI_UP)==ST_ACH_UI_REDRAW && u.category==6u);
    assert(st_ach_ui_key(&u,&v,ST_ACH_UI_A|ST_ACH_UI_DOWN)==ST_ACH_UI_STAY);
    for(cat=0u;cat<7u;cat++){
        st_ach_ui_open(&u);u.category=(uint8_t)cat;st_ach_ui_key(&u,&v,ST_ACH_UI_A);
        do{
            st_ach_ui_key(&u,&v,ST_ACH_UI_A);assert(u.screen==2u);
            for(j=0u;j<18u;j++){st_ach_ui_row(&u,&v,(uint8_t)j,row);assert(strlen(row)<=20u);}
            if(cat==6u){expect(&u,&v,2u,"???");expect(&u,&v,5u,"Hidden achievement");expect(&u,&v,10u,"");}
            ++seen;st_ach_ui_key(&u,&v,ST_ACH_UI_B);st_ach_ui_key(&u,&v,ST_ACH_UI_DOWN);
        }while(u.cursor);
        st_ach_ui_key(&u,&v,ST_ACH_UI_SELECT);st_ach_ui_key(&u,&v,ST_ACH_UI_SELECT);expect(&u,&v,3u,"No matching goals");
        assert(st_ach_ui_key(&u,&v,ST_ACH_UI_A)==ST_ACH_UI_STAY);
    }
    assert(seen==64u);
    v.active=1u;v.budget=20u;v.difficulty=4u;v.visited=74u;v.days=132u;
    detail(&u,&v,2u,1u);expect(&u,&v,2u,"Star Cartographer");expect(&u,&v,11u,"74/120");
    detail(&u,&v,5u,5u);expect(&u,&v,2u,"Peaceful Prosperity");expect(&u,&v,10u,"Still eligible");
    v.destroyed=1u;expect(&u,&v,10u,"Try a new career");
    detail(&u,&v,5u,6u);expect(&u,&v,2u,"The Purist");expect(&u,&v,10u,"Still eligible");
    v.budget=25u;expect(&u,&v,10u,"Try a new career");
    detail(&u,&v,5u,9u);expect(&u,&v,2u,"Moonshot");expect(&u,&v,11u,"Day 132/200");
    v.days=201u;expect(&u,&v,10u,"Try a new career");
    detail(&u,&v,5u,10u);expect(&u,&v,2u,"Small Ship Big Dream");
    set(v.earned,ST_ACH_FIRST_FLIGHT);set(v.earned,ST_ACH_PROFIT);set(v.earned,ST_ACH_LOTTERY);
    assert(!st_ach_ui_toast_start(&t,&v,0u));assert(st_ach_ui_toast_start(&t,&v,1u)==2u);
    st_ach_ui_toast_row(&t,&v,1u,row);assert(!strcmp(row,"First Flight"));
    st_ach_ui_toast_row(&t,&v,2u,row);assert(!strcmp(row,"Turning a Profit"));
    assert(!st_ach_ui_toast_ack(&t,0u,v.earned,v.acknowledged));
    for(i=0u;i<179u;i++)assert(!st_ach_ui_toast_tick(&t,1u));
    assert(!st_ach_ui_toast_tick(&t,0u));assert(!st_ach_ui_toast_ack(&t,0u,v.earned,v.acknowledged));
    assert(st_ach_ui_toast_start(&t,&v,1u)==2u);
    for(i=0u;i<180u;i++)assert(st_ach_ui_toast_tick(&t,1u)==(i==179u));
    assert(!st_ach_ui_toast_ack(&t,1u,v.earned,v.acknowledged)); /* different family profile */
    assert(st_ach_ui_toast_start(&t,&v,1u)==2u);
    set(v.earned,ST_ACH_UPGRADE); /* unlock after the visible batch was selected */
    for(i=0u;i<180u;i++)assert(st_ach_ui_toast_tick(&t,1u)==(i==179u));
    assert(st_ach_ui_toast_ack(&t,0u,v.earned,v.acknowledged)==2u);
    assert(v.acknowledged[0]==10u && !v.acknowledged[7]);
    assert(st_ach_ui_toast_start(&t,&v,1u)==2u && t.ids[0]==ST_ACH_UPGRADE && t.ids[1]==ST_ACH_LOTTERY);
    for(i=0u;i<180u;i++)st_ach_ui_toast_tick(&t,1u);
    assert(st_ach_ui_toast_ack(&t,0u,v.earned,v.acknowledged)==2u);
    assert(!st_ach_ui_toast_start(&t,&v,1u));
    memset(v.earned,255,sizeof(v.earned));st_ach_ui_open(&u);expect(&u,&v,1u,"Earned: 64/64");
    puts("PASS: all 64 controller details, filters, challenge eligibility and profile-scoped timed notification batches");return 0;
}
