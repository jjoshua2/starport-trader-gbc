/* Host UI model, durable notices and actual engine round trip. */
#include "achievement_experience.h"
#include "career.h"
#include "campaign.h"
#include "news.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g,prior,loaded;
static STAchievementState s,reload,base;
static STHighScores scores;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static int voyage(uint8_t dest){
    unsigned i;
    if(st_game_travel(&g,dest)!=ST_TRADE_OK)return 0;
    for(i=0u;i<200u && g.encounter.active && !g.game_over;i++){
        uint8_t actions[4],sel=0,n=st_game_encounter_options(&g,actions,&sel),j,act=255u;
        for(j=0u;j<n;j++)if(actions[j]==ST_ENC_ACTION_IGNORE || actions[j]==ST_ENC_ACTION_INSPECT){act=actions[j];break;}
        if(act==255u)for(j=0u;j<n;j++)if(actions[j]==ST_ENC_ACTION_FLEE){act=actions[j];break;}
        if(act==255u)return 0;
        if(st_game_encounter_action(&g,act)==ST_ENC_OUTCOME_INVALID)return 0;
    }
    return !g.game_over && !g.encounter.active && !g.encounter.arrival_pending && g.current==dest;
}
int main(void){
    STAchievementPage page;
    unsigned i,j,goal,seed;
    uint8_t seen[ST_ACH_COUNT]={0};
    uint8_t origin,target;
    STAchToast toast={0};STAchView view;
    uint32_t cash;
    char headline[96],again[96];
    st_scores_clear(&scores);
    assert(st_game_new(&g,97001u,0u));
    assert(st_career_copy_name(g.commander_name,"MIRA VOSS"));
    /* Prior captain achievement history is a fixture; victory is finalized
     * via the actual ending API. The next career uses real travel. */
    st_ach_record(&s,ST_ACH_CARTOGRAPHER);
    st_save_store_achievement_slots(ram,&g,&scores,&s);
    g.campaign.moon_bought=1u;g.current=ST_EVENT_UTOPIA;
    assert(st_career_finish(&g,&scores,ST_CAREER_CHARTERED));
    st_ach_observe(&s,&g);st_save_store_achievement_slots(ram,&g,&scores,&s);
    base=s;st_ach_begin(&base);
    assert(st_ach_progress(&base,&g,ST_ACH_CARTOGRAPHER,&goal)==ST_SYSTEMS && goal==ST_SYSTEMS);
    assert(st_ach_progress(&base,&g,ST_ACH_COMPLETIONIST,&goal)>0u && goal==63u);
    for(i=0u;i<ST_ACH_CATEGORIES;i++)for(j=0u;j<8u;j++){
        unsigned k;st_ach_page(&base,(uint8_t)i,j,&page);
        assert(page.earned<=page.total && page.count<=ST_ACH_PAGE_ROWS);
        for(k=0u;k<page.count;k++){
            unsigned id=page.ids[k];
            assert(id<ST_ACH_COUNT && !seen[id]++);
            assert(strlen(page.rows[k])<=20u);
            if(st_ach_catalog[id].hidden && !st_ach_has(base.profile,id)){
                assert(!strcmp(page.rows[k],"- ???"));
                assert(!strcmp(st_ach_requirement(base.profile,id),"Hidden achievement"));
                assert(st_ach_progress(&base,0,id,&goal)==0u);
            }
        }
    }
    for(i=0u;i<ST_ACH_COUNT;i++)assert(seen[i]==1u);
    st_ach_page(&base,1u,0u,&page);assert(page.total==5u);
    st_ach_page(&base,3u,0u,&page);assert(page.total==8u);
    st_ach_page(&base,4u,0u,&page);assert(page.total==9u);
    st_ach_page(&base,5u,0u,&page);assert(page.total==11u);
    st_ach_page(&base,6u,0u,&page);assert(page.total==10u);
    /* Choose a deterministic legal start from ordinary generated galaxies.
     * Failed travel attempts use disposable copies, never the live record. */
    for(seed=97002u;seed<97102u;seed++){
        s=base;
        assert(st_game_new(&g,seed,0u));
        assert(st_career_copy_name(g.commander_name,"ORION VALE"));
        ++g.commander_pilot;
        assert(st_ach_capture_start(&s,&g,21u));
        if(!st_legacy_offer(&s,&g,ram))continue;
        origin=s.assignment.origin;target=s.assignment.target;
        prior=g;
        if(!voyage(target) || !voyage(origin))continue;
        g=prior;break;
    }
    assert(seed<97102u);
    assert(st_legacy_headline(&s,headline) && strstr(headline,"MIRA VOSS"));
    assert(!st_legacy_accept(&s,&g) && !st_legacy_read(&s,&g));
    assert(st_news_buy(&g)==ST_TRADE_OK);
    assert(st_legacy_read(&s,&g) && !st_legacy_read(&s,&g));
    assert(st_legacy_accept(&s,&g) && !st_legacy_accept(&s,&g));
    assert(!st_legacy_advance(&s,&g));
    /* No toast during flight, then acknowledgment at a safe point. */
    g.encounter.arrival_pending=1u;st_ach_view(&view,&s,&g,1u,0u);
    assert(!st_ach_ui_toast_start(&toast,&view,st_ach_notice_safe(&g)));
    g.encounter.arrival_pending=0u;st_ach_view(&view,&s,&g,1u,0u);
    assert(st_ach_ui_toast_start(&toast,&view,st_ach_notice_safe(&g)));
    do {
        for(i=0u;i<ST_ACH_UI_TOAST_FRAMES;i++)assert(st_ach_ui_toast_tick(&toast,1u)==(i+1u==ST_ACH_UI_TOAST_FRAMES));
        assert(st_ach_ui_toast_ack(&toast,0u,s.profile,s.acknowledged));
        st_ach_view(&view,&s,&g,1u,0u);
    }while(st_ach_ui_toast_start(&toast,&view,1u));
    st_save_store_achievement_slots(ram,&g,&scores,&s);
    memset(&reload,0,sizeof(reload));
    assert(st_save_load_slots(&loaded,ram));g=loaded;
    assert(st_save_load_achievements(&reload,ram) && st_ach_equal(&s,&reload));s=reload;
    st_ach_view(&view,&s,&g,1u,0u);assert(!st_ach_ui_toast_start(&toast,&view,st_ach_notice_safe(&g)));
    assert(st_legacy_headline(&s,again) && !strcmp(headline,again));
    assert(voyage(target));assert(st_legacy_advance(&s,&g));
    assert(!st_legacy_advance(&s,&g));
    st_save_store_achievement_slots(ram,&g,&scores,&s);
    assert(st_save_load_achievements(&reload,ram));s=reload;
    assert(voyage(origin));cash=g.credits;
    assert(st_legacy_advance(&s,&g) && g.credits==cash+ST_LEGACY_REWARD);
    assert(!st_legacy_advance(&s,&g) && st_ach_has(s.profile,ST_ACH_LEGACY_QUEST));
    st_save_store_achievement_slots(ram,&g,&scores,&s);
    assert(st_save_load_slots(&loaded,ram) && st_save_load_achievements(&reload,ram));
    assert(!st_legacy_advance(&reload,&loaded) && loaded.credits==g.credits);
    assert(!st_legacy_offer(&reload,&loaded,ram));
    st_ach_view(&view,&reload,&loaded,1u,0u);assert(st_ach_ui_toast_start(&toast,&view,st_ach_notice_safe(&loaded))==1u && toast.ids[0]==ST_ACH_LEGACY_QUEST);
    puts("PASS: 20-column achievement browser, safe persistent notifications, named newspaper and real round-trip legacy quest with one payment");
    printf("Example headline: %s\n",headline);
    return 0;
}
