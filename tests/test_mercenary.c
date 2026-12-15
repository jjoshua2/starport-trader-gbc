/* Original named roster, skills, wages and persistence. */
#include "mercenary.h"
#include "crew.h"
#include "campaign.h"
#include "save_codec.h"
#include "recovery.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static STGame g,old,loaded;
static uint8_t ram[ST_SAVE_RAM_BANK_BYTES];
static void preview_setup(uint8_t difficulty){
    assert(st_game_new(&g,83837UL,difficulty));
    g.credits=2000000UL;g.galaxy.systems[g.current].market.tech=7u;
    assert(st_game_purchase_ship(&g,7u)==ST_TRADE_OK);
    g.current=g.mercenaries.home[0];
    /* Legal raw values from the named Alyssa example, held constant while
     * independently exercising each difficulty and equipment combination. */
    g.mercenaries.skills[0][0]=0x57u;g.mercenaries.skills[0][1]=0xa3u;
}
static void assert_preview(const uint8_t before[4],const uint8_t after[4]){
    uint8_t i,id=st_mercenary_offer(&g);
    uint32_t credits=g.credits,rng=g.galaxy.rng_state;
    uint16_t wages=st_crew_wages(&g)+st_mercenary_wage(&g,id);
    assert(id && st_mercenary_hire_status(&g,id)==ST_TRADE_OK);
    old=g;
    for(i=0u;i<4u;i++){
        assert(st_game_effective_skill(&g,i)==before[i]);
        assert(st_game_skill_after_hire(&g,id,i)==after[i]);
    }
    assert(!memcmp(&g,&old,sizeof(g)));
    assert(st_mercenary_hire(&g,id)==ST_TRADE_OK);
    for(i=0u;i<4u;i++)assert(st_game_effective_skill(&g,i)==after[i]);
    assert(g.credits==credits && g.galaxy.rng_state==rng && st_crew_wages(&g)==wages);
    /* The inverse preview must match either real dismissal. In particular,
     * dismissing slot zero moves slot one into its place. */
    old=g;
    for(i=0u;i<ST_MERC_SLOTS;i++){
        STGame result=g;
        uint8_t k;
        uint8_t status=st_mercenary_dismiss(&result,i);
        assert(status==(g.mercenaries.aboard[i]?ST_TRADE_OK:ST_TRADE_NONE));
        for(k=0u;k<4u;k++)
            assert(st_game_skill_after_dismiss(&g,i,k)==st_game_effective_skill(&result,k));
        assert(st_crew_wages(&result)==wages-st_mercenary_wage(&g,g.mercenaries.aboard[i]));
    }
    assert(!memcmp(&g,&old,sizeof(g)));
    assert(st_game_skill_after_dismiss(&g,ST_MERC_SLOTS,0u)==after[0]);
    g.encounter.active=1u;
    assert(st_game_skill_after_dismiss(&g,0u,0u)==after[0]);
    g=old;
}
static void test_skill_preview(void){
    static const uint8_t before[5][4]={{6,6,6,6},{6,6,6,6},{5,5,5,5},{5,5,5,5},{4,4,4,4}};
    static const uint8_t after[5][4]={{8,6,6,11},{8,6,6,11},{7,5,5,10},{7,5,5,10},{6,4,4,9}};
    static const uint8_t hard_before[4]={8,8,5,8},hard_after[4]={10,8,5,13};
    static const uint8_t impossible_before[4]={9,7,4,4},impossible_after[4]={11,7,4,9};
    static const uint8_t strong[4]={15,10,10,13};
    static const uint8_t capped_before[4]={11,6,9,9},capped_after[4]={16,11,12,14};
    uint8_t i,id;
    for(i=0u;i<5u;i++){
        preview_setup(i);assert_preview(before[i],after[i]);
    }
    preview_setup(3u);
    g.gadget[0]=ST_GADGET_NAVIGATING;g.gadget[1]=ST_GADGET_TARGETING;g.gadget[2]=ST_GADGET_AUTO_REPAIR;
    assert_preview(hard_before,hard_after);
    preview_setup(4u);
    g.gadget[0]=ST_GADGET_NAVIGATING;g.gadget[1]=ST_GADGET_CLOAKING;g.gadget[2]=ST_GADGET_TARGETING;
    assert_preview(impossible_before,impossible_after);
    preview_setup(2u);
    g.mercenaries.skills[1][0]=g.mercenaries.skills[1][1]=0xaau;
    g.current=g.mercenaries.home[1];assert(st_mercenary_hire(&g,2u)==ST_TRADE_OK);
    g.current=g.mercenaries.home[0];
    g.gadget[0]=ST_GADGET_NAVIGATING;g.gadget[1]=ST_GADGET_CLOAKING;g.gadget[2]=ST_GADGET_AUTO_REPAIR;
    assert_preview(strong,strong);
    preview_setup(0u);
    g.mercenaries.skills[0][0]=g.mercenaries.skills[0][1]=0xaau;
    g.campaign_extra.jarek=2u;g.campaign_extra.jarek_location=ST_EVENT_NO_LOCATION;
    g.services.crew_roles=1u<<ST_SKILL_TRADER;
    g.gadget[0]=ST_GADGET_NAVIGATING;g.gadget[1]=ST_GADGET_CLOAKING;g.gadget[2]=ST_GADGET_AUTO_REPAIR;
    assert(st_mercenary_wage(&g,1u)==120u);
    assert_preview(capped_before,capped_after);
    /* Blocked/invalid proposals never fabricate a usable crew slot. */
    preview_setup(2u);g.credits=0u;g.debt=200000UL;
    assert_preview(before[2],after[2]);
    g.current=g.mercenaries.home[1];assert(st_mercenary_hire(&g,2u)==ST_TRADE_OK);
    g.current=g.mercenaries.home[2];id=st_mercenary_offer(&g);old=g;
    assert(st_mercenary_hire_status(&g,id)==ST_TRADE_NO_SLOT);
    for(i=0u;i<4u;i++){
        assert(st_game_skill_after_hire(&g,id,i)==st_game_effective_skill(&g,i));
        assert(st_game_skill_after_hire(&g,0u,i)==st_game_effective_skill(&g,i));
        assert(st_game_skill_after_hire(&g,ST_MERC_ZEETHIBAL+1u,i)==st_game_effective_skill(&g,i));
    }
    assert(st_game_skill_after_hire(&g,id,4u)==1u && st_game_skill_after_hire(0,id,0u)==1u);
    assert(!memcmp(&g,&old,sizeof(g)));
    puts("PASS: read-only hire skills equal actual hires across difficulties, gear, stronger crew, bonuses and caps");
}
static void test_hire_eligibility(void){
    uint8_t passenger,id=1u;
    for(passenger=0u;passenger<4u;passenger++){
        assert(st_game_new(&g,44199UL,2u));
        g.credits=200000UL;g.galaxy.systems[g.current].market.tech=7u;
        assert(st_game_purchase_ship(&g,4u)==ST_TRADE_OK);
        g.current=g.mercenaries.home[id-1u];g.credits=0u;g.debt=200000UL;
        if(passenger==1u)g.campaign_extra.jarek=1u;
        if(passenger==2u)g.wild.status=1u;
        if(passenger==3u)g.services.crew_roles=1u<<ST_SKILL_PILOT;
        old=g;
        assert(st_mercenary_hire_status(&g,id)==(passenger?ST_TRADE_NO_SLOT:ST_TRADE_OK));
        assert(!memcmp(&g,&old,sizeof(g)));
        assert(st_mercenary_hire(&g,id)==(passenger?ST_TRADE_NO_SLOT:ST_TRADE_OK));
        if(passenger)assert(!memcmp(&g,&old,sizeof(g)));
        else assert(g.mercenaries.aboard[0]==id && !g.credits && g.debt==old.debt);
    }
    g=old;g.services.crew_roles=0u;g.current=50u;
    old=g;
    assert(!st_mercenary_offer(&g) && st_mercenary_hire_status(&g,0u)==ST_TRADE_UNAVAILABLE);
    assert(st_mercenary_hire_status(&g,id)==ST_TRADE_UNAVAILABLE && !memcmp(&g,&old,sizeof(g)));
    g.wild.status=2u;old=g;
    assert(st_mercenary_offer(&g)==ST_MERC_ZEETHIBAL);
    assert(st_mercenary_hire_status(&g,ST_MERC_ZEETHIBAL)==ST_TRADE_OK && !memcmp(&g,&old,sizeof(g)));
    assert(!st_mercenary_wage(&g,ST_MERC_ZEETHIBAL));
    assert(st_mercenary_hire(&g,ST_MERC_ZEETHIBAL)==ST_TRADE_OK && !g.credits);
    g=old;g.encounter.active=1u;assert(st_mercenary_hire_status(&g,ST_MERC_ZEETHIBAL)==ST_TRADE_UNAVAILABLE);
    g.encounter.active=0u;g.game_over=1u;assert(st_mercenary_hire_status(&g,ST_MERC_ZEETHIBAL)==ST_TRADE_UNAVAILABLE);
}
static void test_distribution(void){
    static const unsigned skill_weight[]={0u,1u,2u,3u,4u,5u,5u,4u,3u,2u,1u};
    unsigned homes[ST_SYSTEMS]={0},skills[4][11]={{0}},n,i,j;
    const unsigned careers=512u,roster=ST_MERCENARIES+1u;
    for(n=0;n<careers;n++){
        assert(st_game_new(&g,90000UL+n,2u));
        assert(st_mercenary_valid(&g));
        for(i=0;i<ST_MERCENARIES;i++)homes[g.mercenaries.home[i]]++;
        for(i=0;i<roster;i++)for(j=0;j<4u;j++){
            uint8_t packed=g.mercenaries.skills[i][j>>1];
            unsigned s=j&1u?packed>>4:packed&15u;
            assert(s>=1u && s<=10u);skills[j][s]++;
        }
    }
    for(i=0;i<ST_SYSTEMS;i++){
        unsigned expected=careers*ST_MERCENARIES/(ST_SYSTEMS-1u);
        if(i==50u)assert(!homes[i]);
        else assert(homes[i]>expected*60u/100u && homes[i]<expected*140u/100u);
    }
    for(j=0;j<4u;j++)for(i=1;i<=10u;i++){
        unsigned expected=careers*roster*skill_weight[i]/30u;
        assert(skills[j][i]>expected*75u/100u && skills[j][i]<expected*125u/100u);
    }
    puts("PASS: 512 galaxies, unique uniform crew homes and original triangular skills (distribution guardrails)");
}
int main(void){
    uint8_t i,j,k,id=1u,id2=2u,destination,skill,max;
    uint16_t wage;
    uint32_t rng,credits;
    test_hire_eligibility();
    test_skill_preview();
    test_distribution();
    for(i=1;i<=16u;i++){
        assert(st_game_new(&g,(uint32_t)i*123457UL,2u));
        assert(st_mercenary_valid(&g) && !st_mercenary_count(&g));
        rng=g.galaxy.rng_state;old=g;st_mercenary_init(&g);
        assert(g.mercenaries.skills[ST_MERCENARIES][0] && g.mercenaries.skills[ST_MERCENARIES][1]);
        assert(g.galaxy.rng_state==rng && !memcmp(&g,&old,sizeof(g)));
        for(j=1u;j<=ST_MERCENARIES;j++){
            assert(g.mercenaries.home[j-1u]<ST_SYSTEMS && g.mercenaries.home[j-1u]!=50u);
            for(k=0;k<4u;k++){
                skill=st_mercenary_skill(&g,j,k);assert(skill>=1u && skill<=10u);
            }
            g.current=g.mercenaries.home[j-1u];assert(st_mercenary_offer(&g)==j);
        }
    }
    assert(st_game_new(&g,44199UL,2u));
    g.current=g.mercenaries.home[id-1u];
    old=g;
    assert(st_mercenary_hire(&g,id)==ST_TRADE_NO_SLOT && !memcmp(&g,&old,sizeof(g)));
    g.credits=1000000UL;g.galaxy.systems[g.current].market.tech=7u;
    assert(st_game_purchase_ship(&g,7u)==ST_TRADE_OK);
    old=g;
    assert(st_mercenary_hire(&g,id2)==ST_TRADE_UNAVAILABLE && !memcmp(&g,&old,sizeof(g)));
    credits=g.credits;rng=g.galaxy.rng_state;
    assert(st_mercenary_hire(&g,id)==ST_TRADE_OK && g.credits==credits && g.galaxy.rng_state==rng);
    assert(!st_mercenary_offer(&g));
    g.current=g.mercenaries.home[id2-1u];
    assert(st_mercenary_hire(&g,id2)==ST_TRADE_OK && st_crew_count(&g)==2u);
    for(k=0;k<4u;k++){
        max=5u;skill=st_mercenary_skill(&g,id,k);if(skill>max)max=skill;
        skill=st_mercenary_skill(&g,id2,k);if(skill>max)max=skill;
        assert(st_game_effective_skill(&g,k)==max);
    }
    wage=0u;
    for(k=0;k<4u;k++)wage+=(uint16_t)(3u*(st_mercenary_skill(&g,id,k)+st_mercenary_skill(&g,id2,k)));
    assert(st_crew_wages(&g)==wage);
    g.galaxy.systems[g.current].market.tech=7u;
    assert(st_game_purchase_ship(&g,ST_SHIP_GNAT)==ST_TRADE_NO_SLOT);
    st_save_store_slots(ram,&g);assert(st_save_load_slots(&loaded,ram));
    assert(!memcmp(&g.mercenaries,&loaded.mercenaries,sizeof(g.mercenaries)));
    assert(st_mercenary_dismiss(&g,0u)==ST_TRADE_OK && g.mercenaries.aboard[0]==id2 && !g.mercenaries.aboard[1]);
    st_save_store_slots(ram,&g);
    ram[ST_SAVE_FIELD_OFFSET(1u,mercenaries)]^=1u;
    assert(st_save_load_slots(&loaded,ram) && st_mercenary_count(&loaded)==2u);
    g=loaded;
    wage=st_crew_wages(&g);
    for(destination=0u;destination<ST_SYSTEMS;destination++)
        if(destination!=g.current && !st_is_wormhole_route(&g.galaxy,g.current,destination) &&
           st_within_travel_range(&g.galaxy.systems[g.current],&g.galaxy.systems[destination],g.fuel))break;
    assert(destination<ST_SYSTEMS);
    g.credits=wage-1u;old=g;
    assert(st_game_travel(&g,destination)==ST_TRAVEL_NO_FUNDS && !memcmp(&g,&old,sizeof(g)));
    g.credits=wage;
    assert(st_game_travel(&g,destination)==ST_TRADE_OK && g.credits==0u && g.services.fees_paid==wage);
    g.services.escape_pod=1u;g.hull=0u;
    assert(st_recovery_on_loss(&g) && !st_mercenary_count(&g));
    assert(st_game_new(&g,44199UL,2u));
    memset(ram,0,sizeof(ram));st_save_store_slots(ram,&g);
    assert(st_save_load_slots(&loaded,ram) && st_mercenary_valid(&loaded));
    assert(!memcmp(&g.mercenaries,&loaded.mercenaries,sizeof(g.mercenaries)));
    puts("PASS: named mercenary locations, original skill and wage rules, hiring, dismissal, recovery and persistence");
    return 0;
}
