/* Tests the same row renderer/controller that the GBC renderer calls. */
#include "achievement_ui.h"
#include "achievement_skin.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void set(uint8_t *mask,unsigned id){mask[id>>3]|=(uint8_t)(1u<<(id&7u));}
static void expect(const STAchUI *u,const STAchView *v,uint8_t row,const char *text){char buf[21];st_ach_ui_row(u,v,row,buf);assert(!strcmp(buf,text));}
static void detail(STAchUI *u,const STAchView *v,uint8_t cat,uint8_t cursor){st_ach_ui_open(u);u->category=cat;assert(st_ach_ui_key(u,v,ST_ACH_UI_A)==ST_ACH_UI_REDRAW);u->cursor=cursor;assert(st_ach_ui_key(u,v,ST_ACH_UI_A)==ST_ACH_UI_REDRAW);}
static void footer(const STAchUI *u,const STAchView *v,uint8_t action){
    static const uint8_t left[3][6]={
        {0,0,0,0,0,0},
        {ACH_A,0,'O'-32,'p'-32,'e'-32,'n'-32},
        {ACH_A,0,'I'-32,'n'-32,'f'-32,'o'-32}
    };
    static const uint8_t right[6]={ACH_B,0,'B'-32,'a'-32,'c'-32,'k'-32};
    uint8_t tiles[20],attrs[20];unsigned i;
    expect(u,v,17u,action==1u?"A: Open  B: Back":action==2u?"A: Info  B: Back":"B: Back");
    st_ach_skin_row(u,v,17u,tiles,attrs);
    assert(!memcmp(tiles,left[action],6u) && !memcmp(tiles+14u,right,6u));
    for(i=6u;i<14u;i++)assert(!tiles[i]);
    for(i=0u;i<20u;i++)assert(attrs[i]==ACH_HEADER);
}
static void filter_actions(void){
    STAchView view={0},saved;STAchUI ui;unsigned profile,cat,filter;
    for(profile=0u;profile<3u;profile++){
        /* Empty, complete-but-new, and complete-and-acknowledged profiles.
         * All is always populated: every category has catalog entries. */
        memset(view.earned,profile?255:0,sizeof(view.earned));
        memset(view.acknowledged,profile==2u?255:0,sizeof(view.acknowledged));
        saved=view;
        for(cat=0u;cat<ST_ACH_UI_CATEGORIES;cat++){
            st_ach_ui_open(&ui);ui.category=(uint8_t)cat;footer(&ui,&view,1u);
            assert(st_ach_ui_key(&ui,&view,ST_ACH_UI_A)==ST_ACH_UI_REDRAW);
            for(filter=0u;filter<4u;filter++){
                uint8_t populated=(uint8_t)(filter==ST_ACH_UI_ALL ||
                    (filter==ST_ACH_UI_UNFINISHED?!profile:
                     filter==ST_ACH_UI_EARNED?profile!=0u:profile==1u));
                assert(ui.filter==filter && ui.cursor==0u);
                footer(&ui,&view,populated?2u:0u);
                expect(&ui,&view,16u,"Select: Filter");
                if(populated){
                    assert(st_ach_ui_key(&ui,&view,ST_ACH_UI_A)==ST_ACH_UI_REDRAW && ui.screen==2u);
                    footer(&ui,&view,0u);
                    assert(st_ach_ui_key(&ui,&view,ST_ACH_UI_B)==ST_ACH_UI_REDRAW && ui.screen==1u);
                }else{
                    expect(&ui,&view,3u,"No matching goals");
                    assert(st_ach_ui_key(&ui,&view,ST_ACH_UI_A)==ST_ACH_UI_STAY && ui.screen==1u);
                    footer(&ui,&view,0u);
                }
                assert(st_ach_ui_key(&ui,&view,ST_ACH_UI_SELECT)==ST_ACH_UI_REDRAW);
            }
            /* Returning from an empty New list restores Info on All. */
            footer(&ui,&view,2u);
            assert(st_ach_ui_key(&ui,&view,ST_ACH_UI_A|ST_ACH_UI_B)==ST_ACH_UI_REDRAW && !ui.screen);
            footer(&ui,&view,1u);
        }
        assert(!memcmp(&view,&saved,sizeof(view)));
    }
}
static void profile_context(void){
    STAchView v={0},before;STAchUI u;
    /* A title/records caller deliberately has no live-game snapshot.
     * This is the same context for empty, active and completed profiles;
     * it must not infer that their saved career is absent. */
    v.profile_only=1u;v.ships=3u;
    before=v;
    detail(&u,&v,2u,0u);expect(&u,&v,10u,"Current career");
    expect(&u,&v,11u,"View from Career");
    detail(&u,&v,5u,6u);expect(&u,&v,10u,"View from Career");
    detail(&u,&v,1u,4u);expect(&u,&v,10u,"Lifetime progress");
    expect(&u,&v,11u,"3/10");
    assert(!memcmp(&before,&v,sizeof(v)));
    set(v.earned,ST_ACH_EXPLORER);
    detail(&u,&v,2u,0u);expect(&u,&v,11u,"Completed");
    memset(v.earned,0,sizeof(v.earned));
    v.profile_only=0u;
    expect(&u,&v,11u,"No active career");
    detail(&u,&v,5u,6u);expect(&u,&v,10u,"No active career");
    v.active=1u;v.budget=20u;v.difficulty=4u;v.visited=1u;
    expect(&u,&v,10u,"Still eligible");
    detail(&u,&v,2u,0u);expect(&u,&v,11u,"1/30");
}
/* The exact tile packet used by the GBC renderer. Check every row and
 * every detail, independent of font rendering or screenshot sampling. */
static void skin_tests(void){
    STAchView v={0};STAchUI u={0};uint8_t t[22],a[22],art[16];unsigned cat,row,col,pass,n=0;
    v.earned[0]=10u;v.active=1u;v.visited=74u;v.budget=20u;v.difficulty=4u;
    st_ach_skin_row(&u,&v,0u,t+1,a+1);assert(t[1]==ACH_TROPHY);
    st_ach_skin_row(&u,&v,2u,t+1,a+1);assert(t[2]==ACH_BAR_LEFT && t[3]==ACH_BAR_0+4u && t[4]==ACH_BAR_0 && t[19]==ACH_BAR_RIGHT);
    st_ach_skin_row(&u,&v,4u,t+1,a+1);assert(t[1]==ACH_CURSOR && t[2]==ACH_ROCKET && a[1]==ACH_SELECTED);
    st_ach_skin_row(&u,&v,17u,t+1,a+1);assert(t[1]==ACH_A && t[15]==ACH_B);
    detail(&u,&v,2u,1u);assert(st_ach_skin_badge(&u,&v)==ST_ACH_CARTOGRAPHER);
    st_ach_skin_row(&u,&v,12u,t+1,a+1);assert(t[2]==ACH_BAR_LEFT && t[3]==ACH_BAR_8 && t[12]==ACH_BAR_0+6u && t[13]==ACH_BAR_0);
    for(pass=0;pass<2;pass++){
        if(pass)memset(v.earned,255,sizeof(v.earned));
        if(pass){
            st_ach_ui_open(&u);
            for(row=4u;row<=16u;row+=2u){
                st_ach_skin_row(&u,&v,(uint8_t)row,t,a);
                assert(t[19] && !t[14]); /* space before even the widest count */
            }
        }
        for(cat=0;cat<ST_ACH_UI_CATEGORIES;cat++){
            st_ach_ui_open(&u);u.category=(uint8_t)cat;st_ach_ui_key(&u,&v,ST_ACH_UI_A);
            do{
                for(row=0;row<18;row++){
                    t[0]=t[21]=a[0]=a[21]=0x5au;st_ach_skin_row(&u,&v,(uint8_t)row,t+1,a+1);
                    assert(t[0]==0x5au && t[21]==0x5au && a[0]==0x5au && a[21]==0x5au);
                    for(col=1;col<=20;col++)assert(a[col]<8u);
                }
                /* The wrapped final word, status and new marker must all
                 * survive in the same 20 cells, including the longest suffix. */
                if(cat==5u && u.cursor==5u){
                    const char *status=pass?"Earned":"Locked";
                    st_ach_skin_row(&u,&v,14u,t,a);
                    assert(t[2]==128u+'P'-'A' && t[11]==154u+'y'-'a');
                    assert(!t[12] && t[13]==(pass?ACH_NEW:0u));
                    for(col=0;col<6u;col++)assert(t[14+col]==status[col]-' ');
                }
                st_ach_ui_key(&u,&v,ST_ACH_UI_A);assert(u.screen==2u);++n;
                if(cat==6u && !pass)assert(st_ach_skin_badge(&u,&v)==ST_ACH_COUNT);
                for(row=0;row<18;row++){
                    t[0]=t[21]=a[0]=a[21]=0x5au;st_ach_skin_row(&u,&v,(uint8_t)row,t+1,a+1);
                    assert(t[0]==0x5au && t[21]==0x5au && a[0]==0x5au && a[21]==0x5au);
                    for(col=1;col<=20;col++)assert(a[col]<8u);
                    if(row>=2u && row<=4u)assert(t[1]==ACH_BADGE_FIRST+(row-2u)*3u);
                }
                st_ach_ui_key(&u,&v,ST_ACH_UI_B);st_ach_ui_key(&u,&v,ST_ACH_UI_DOWN);
            }while(u.cursor);
        }
    }
    assert(n==128u);
    /* Every actual catalog badge has distinct art. Unknown secrets all use
     * the same sentinel before unlock; no artwork or save-state side channel. */
    {uint8_t pictures[ST_ACH_COUNT+1u][144];unsigned i,j,k;
     for(i=0u;i<=ST_ACH_COUNT;i++){
         for(k=0u;k<9u;k++)st_ach_skin_tile((uint8_t)(ACH_BADGE_FIRST+k),(uint8_t)i,pictures[i]+16u*k);
         for(j=0u;j<i;j++)assert(memcmp(pictures[i],pictures[j],144u)!=0);
     }
     memset(v.earned,0,sizeof(v.earned));
     detail(&u,&v,6u,0u);assert(st_ach_skin_badge(&u,&v)==ST_ACH_COUNT);
     set(v.earned,ST_ACH_OG);assert(st_ach_skin_badge(&u,&v)==ST_ACH_OG);
    }
    /* Exact shared action keycaps from the native trade-panel design. */
    {static const uint8_t caps[32]={60,60,102,102,219,219,219,219,195,195,219,219,90,90,60,60,
        60,60,70,70,219,219,199,199,219,219,219,219,70,70,60,60};
     st_ach_skin_tile(ACH_A,0u,art);assert(!memcmp(art,caps,16u));
     st_ach_skin_tile(ACH_B,0u,art);assert(!memcmp(art,caps+16u,16u));}
}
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
    skin_tests();filter_actions();profile_context();
    puts("PASS: truthful actions in every category/filter, thin aligned labels and read-only navigation");
    puts("PASS: tile packets, 128 detail states, graphical footer, category icons and pixel progress");
    puts("PASS: all 64 controller details, filters, challenge eligibility and profile-scoped timed notification batches");return 0;
}
